import type {Plugin, Rollup, UserConfig} from "vite";

import {isScriptModule} from "../module-id.js";
import type {CrResolvedOptions} from "../types.js";
import {modulesDefine, optionModules} from "./native-modules.js";
import {BUNDLE_FILE_NAME, bundleDefines} from "./output.js";

const FORBIDDEN_IMPORT_META_RE = /\bimport\s*\.\s*meta\s*\.\s*(?:url|glob|globEager|hot|env(?!\s*\.\s*CREACT_ASSETS_BASE\b))\b/;

function bundleConfig(options: CrResolvedOptions, isProd: boolean): UserConfig {
  return {
    define: {
      ...bundleDefines(isProd, options.assetsBase),
      ...modulesDefine(optionModules(options)),
    },

    ssr: {
      noExternal: true,
    },

    esbuild: {
      target: options.target,
    },

    build: {
      target: options.target,
      cssCodeSplit: false,
      assetsInlineLimit: 0,
      modulePreload: false,
      sourcemap: !isProd,
      rollupOptions: {
        output: {
          format: "es",
          entryFileNames: BUNDLE_FILE_NAME,
          chunkFileNames: BUNDLE_FILE_NAME,
          inlineDynamicImports: true,
          assetFileNames: "[name][extname]",
          manualChunks: undefined,
        },
        onwarn(warning, defaultHandler) {
          if (warning.code === "EMPTY_BUNDLE") return;

          defaultHandler(warning);
        },
      },
    },
  };
}

function forbiddenImportMeta(code: string, id: string): string | null {
  if (id.includes("node_modules") || !isScriptModule(id)) return null;

  return code.match(FORBIDDEN_IMPORT_META_RE)?.[0] ?? null;
}

function removeCssAssets(bundle: Rollup.OutputBundle): void {
  for (const [fileName, output] of Object.entries(bundle)) {
    if (output.type === "asset" && fileName.endsWith(".css")) delete bundle[fileName];
  }
}

export function bundleConfigPlugin(options: CrResolvedOptions): Plugin {
  return {
    name: "vite-plugin-creact:bundle-config",

    config(_userConfig, env): UserConfig {
      return bundleConfig(options, env.mode === "production");
    },

    transform(code, id) {
      const usage = forbiddenImportMeta(code, id);
      if (usage) {
        this.warn(`[creact] '${usage}' is not available in the QuickJS runtime. Use a bridge query or build-time constant instead. (${id})`);
      }

      return null;
    },

    generateBundle: {
      order: "post",
      handler(_options, bundle) {
        removeCssAssets(bundle);
      },
    },
  };
}
