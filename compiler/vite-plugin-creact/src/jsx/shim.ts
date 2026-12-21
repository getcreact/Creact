import type {Plugin} from "vite";

import {cleanModuleId, isJsxModule} from "../module-id.js";
import type {CrResolvedOptions} from "../types.js";
import {rewriteJsxIntrinsics} from "./rewrite.js";

function errorMessage(error: unknown): string {
  return error instanceof Error ? error.message : String(error);
}

export function jsxShimPlugin({shimInDev}: Pick<CrResolvedOptions, "shimInDev">): Plugin {
  let isBuild = false;

  return {
    name: "vite-plugin-creact:jsx-shim",
    enforce: "pre",

    configResolved(config) {
      isBuild = config.command === "build";
    },

    transform(code, id) {
      if (!isBuild && !shimInDev) return null;

      if (!isJsxModule(id)) return null;

      const cleanId = cleanModuleId(id);

      try {
        return rewriteJsxIntrinsics(code, cleanId);
      } catch (error) {
        this.warn(`[creact] jsx-shim could not parse ${cleanId}, so its HTML tags were not rewritten: ${errorMessage(error)}`);

        return null;
      }
    },
  };
}
