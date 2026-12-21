import type {Plugin as EsbuildPlugin} from "esbuild";

import {SCRIPT_FILE_RE} from "../module-id.js";
import {filesBesideEntry, JSX_IMPORT_SOURCE} from "../runtime/entry.js";
import type {CrOnDemandModules} from "./types.js";

const EMPTY_MODULE = {contents: "export {};", loader: "js"} as const;

function anchoredSpecifierFilter(specifiers: readonly string[]): RegExp {
  const escaped = specifiers.map((specifier) => specifier.replace(/[.*+?^${}()|[\]\\]/g, "\\$&"));

  return new RegExp(`^(${escaped.join("|")})$`);
}

export function runtimeResolverEsbuildPlugin(runtimeJsEntry: string, runtimeEntry: string): EsbuildPlugin {
  const entryFilter = anchoredSpecifierFilter([JSX_IMPORT_SOURCE, runtimeJsEntry]);
  const besideEntry = filesBesideEntry(runtimeEntry);
  const besideFilter = anchoredSpecifierFilter([...besideEntry.keys()]);

  return {
    name: "creact-runtime-resolver",
    setup(buildHandle) {
      buildHandle.onResolve({filter: entryFilter}, () => ({path: runtimeEntry}));
      buildHandle.onResolve({filter: besideFilter}, (args) => {
        const sibling = besideEntry.get(args.path);

        return sibling ? {path: sibling} : undefined;
      });
    },
  };
}

export function onDemandEsbuildPlugin(modules: CrOnDemandModules, keep: (gate: string) => boolean, visit?: (file: string) => Promise<void>): EsbuildPlugin {
  return {
    name: "creact-on-demand-globals",
    setup(buildHandle) {
      buildHandle.onLoad({filter: SCRIPT_FILE_RE, namespace: "file"}, async (args) => {
        const gate = modules.gateOf(args.path);
        if (gate) return keep(gate) ? undefined : EMPTY_MODULE;

        await visit?.(args.path);

        return undefined;
      });
    },
  };
}
