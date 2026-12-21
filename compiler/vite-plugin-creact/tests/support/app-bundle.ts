import {readFileSync} from "node:fs";
import path from "node:path";

import {buildAppBundle} from "../../src/bundle/build";
import type {CrBuildAppBundleOptions} from "../../src/bundle/types";
import {RUNTIME_ENTRY, withProject} from "./vite-project";

export function esbuildBundle(source: string, options: Partial<CrBuildAppBundleOptions> = {}): Promise<string> {
  return withProject({"entry.js": source}, async (dir) => {
    const result = await buildAppBundle({
      entry: path.join(dir, "entry.js"),
      outDir: path.join(dir, "dist"),
      mode: "production",
      runtimeJsEntry: RUNTIME_ENTRY,
      ...options,
    });

    return readFileSync(result.bundlePath, "utf8");
  });
}
