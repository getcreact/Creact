import {normalizePath, type Plugin, type Rollup} from "vite";

import type {StyleAccumulator} from "../extract/accumulator.js";
import {isGlobalCssRequest} from "../extract/css-order.js";
import {resolveRuntimeEntryOrThrow} from "../runtime/entry.js";
import type {CrResolvedOptions} from "../types.js";
import {STYLE_FEATURES} from "./on-demand-features.js";
import {globalsSetupPath} from "./on-demand-globals.js";
import {onDemandModules, onDemandSelection} from "./on-demand-selection.js";
import {styleFeaturesOf} from "./style-features.js";
import type {CrFeatureUsage, CrOnDemandModules, CrOnDemandSelection} from "./types.js";

const GLOBALS_SPECIFIER = "virtual:creact-globals";

const GLOBALS_ID = `\0${GLOBALS_SPECIFIER}`;

type CrOnDemandPlugin = Plugin<CrFeatureUsage> & {api: CrFeatureUsage};

async function reachesRuntime(context: Rollup.PluginContext, entry: string, isRuntime: (id: string) => boolean): Promise<boolean> {
  const seen = new Set([entry, GLOBALS_ID]);
  const pending = [entry];
  for (let id = pending.pop(); id !== undefined; id = pending.pop()) {
    const info = await context.load({id, resolveDependencies: true});
    for (const dependency of [...info.importedIds, ...info.dynamicallyImportedIds]) {
      if (isRuntime(dependency)) return true;
      if (seen.has(dependency) || context.getModuleInfo(dependency)?.isExternal) continue;

      seen.add(dependency);
      pending.push(dependency);
    }
  }

  return false;
}

function keepSelectedGates(context: Rollup.PluginContext, gates: ReadonlyMap<string, string>, selection: CrOnDemandSelection): void {
  for (const [id, name] of gates) {
    const gateInfo = context.getModuleInfo(id);
    if (gateInfo && selection.keeps(name)) gateInfo.moduleSideEffects = true;
  }
}

export function onDemandGlobalsPlugin(options: CrResolvedOptions, accumulator: StyleAccumulator, platform: NodeJS.Platform): CrOnDemandPlugin {
  let modules: CrOnDemandModules | null = null;
  let setupImport = "";
  let entry = "";
  let isProd = true;
  let selection: CrOnDemandSelection = onDemandSelection(options.globals, isProd, options.features);
  const gates = new Map<string, string>();

  return {
    name: "vite-plugin-creact:on-demand-globals",
    api: {uses: (feature) => selection.keeps(feature)},
    apply: "build",

    configResolved(config) {
      const runtimeEntry = resolveRuntimeEntryOrThrow(options.runtimeJsEntry, config.root);
      isProd = config.mode === "production";
      modules = onDemandModules(runtimeEntry, platform);
      setupImport = `import ${JSON.stringify(normalizePath(globalsSetupPath(runtimeEntry)))};\n`;
    },

    buildStart() {
      selection = onDemandSelection(options.globals, isProd, options.features);
      if (!isProd) selection.require(STYLE_FEATURES);
      gates.clear();
    },

    resolveId: (source) => (source === GLOBALS_SPECIFIER ? GLOBALS_ID : null),

    async load(id) {
      if (id !== GLOBALS_ID || !modules) return null;

      return (await reachesRuntime(this, entry, modules.isRuntime)) ? setupImport : "";
    },

    transform(code, id) {
      if (!modules || modules.isRuntime(id) || !this.getModuleInfo(id)?.isEntry) return null;

      entry = id;

      return {code: `import "${GLOBALS_SPECIFIER}";\n${code}`, map: null};
    },

    moduleParsed(info) {
      if (!modules || info.id === GLOBALS_ID) return;

      const gate = modules.gateOf(info.id);
      if (gate) {
        gates.set(info.id, gate);
        info.moduleSideEffects = selection.keeps(gate);
        return;
      }
      if (isGlobalCssRequest(info.id)) {
        selection.require(styleFeaturesOf(accumulator.snapshotAll()));
        keepSelectedGates(this, gates, selection);
        return;
      }
      if (info.code == null || modules.isRuntime(info.id)) return;

      if (selection.scan(info.code, info.id)) keepSelectedGates(this, gates, selection);
    },
  };
}
