export const BUNDLE_FILE_NAME = "app.bundle.js";

export const MODULES_FILE_NAME = "creact-modules.json";

export function bundleDefines(isProd: boolean, assetsBase: string): Record<string, string> {
  return {
    "process.env.NODE_ENV": JSON.stringify(isProd ? "production" : "development"),
    "import.meta.env.CREACT_ASSETS_BASE": JSON.stringify(assetsBase),
  };
}
