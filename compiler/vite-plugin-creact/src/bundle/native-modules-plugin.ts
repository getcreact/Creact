import type {Plugin} from "vite";

import type {CrResolvedOptions} from "../types.js";
import {moduleManifestSource, nativeModules} from "./native-modules.js";
import {MODULES_FILE_NAME} from "./output.js";
import type {CrFeatureUsage} from "./types.js";

export default function nativeModulesManifestPlugin(options: CrResolvedOptions, usage: CrFeatureUsage): Plugin {
  return {
    name: "vite-plugin-creact:native-modules",
    apply: "build",

    generateBundle() {
      this.emitFile({type: "asset", fileName: MODULES_FILE_NAME, source: moduleManifestSource(nativeModules(options, (feature) => usage.uses(feature)))});
    },
  };
}
