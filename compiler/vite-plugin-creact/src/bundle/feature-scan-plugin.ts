import MagicString from "magic-string";
import type {Plugin} from "vite";

import {cleanModuleId, isScriptModule} from "../module-id.js";
import {resolveRuntimeEntryOrThrow} from "../runtime/entry.js";
import type {CrResolvedOptions} from "../types.js";
import {FEATURE_USES, isReactPackageSource, SCANNED_FEATURES} from "./on-demand-features.js";
import {onDemandModules} from "./on-demand-selection.js";
import type {CrFeaturesOptions, CrOnDemandModules} from "./types.js";

export const SCANNED_FEATURES_GLOBAL = "__creactScannedFeatures";

interface CrFeatureScan {
  newlyNamed(code: string): string[];
}

export function featureScan(options: CrFeaturesOptions): CrFeatureScan {
  const excluded = new Set<string>(options.exclude);
  const pending = new Set<string>(options.include);
  const named = new Set<string>(options.include);

  return {
    newlyNamed(code) {
      for (const name of SCANNED_FEATURES) {
        if (!named.has(name) && FEATURE_USES[name].test(code)) pending.add(name);
      }

      const found = [...pending].filter((name) => !excluded.has(name));
      for (const name of pending) named.add(name);
      pending.clear();

      return found;
    },
  };
}

export function featureAnnouncement(names: readonly string[]): string {
  const scanned = `globalThis.${SCANNED_FEATURES_GLOBAL}`;

  return `{const s=${scanned}??=new Set();for(const f of ${JSON.stringify(names)})s.add(f)}`;
}

export function featureScanPlugin(options: CrResolvedOptions, platform: NodeJS.Platform): Plugin {
  let modules: CrOnDemandModules | null = null;
  let scan = featureScan(options.features);
  let announced = false;

  return {
    name: "vite-plugin-creact:feature-scan",
    apply: "serve",

    configResolved(config) {
      modules = onDemandModules(resolveRuntimeEntryOrThrow(options.runtimeJsEntry, config.root), platform);
    },

    buildStart() {
      scan = featureScan(options.features);
      announced = false;
    },

    transform(code, id) {
      if (!modules || !isScriptModule(id)) return null;

      const file = cleanModuleId(id);
      if (modules.isRuntime(file) || isReactPackageSource(file)) return null;

      const names = scan.newlyNamed(code);
      if (announced && names.length === 0) return null;

      announced = true;
      const announcedCode = new MagicString(code).prepend(featureAnnouncement(names));

      return {code: announcedCode.toString(), map: announcedCode.generateMap({source: file, hires: true})};
    },
  };
}
