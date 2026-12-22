import {describe, expect, test} from "bun:test";

import {removeProject, startDevServer, writeProject} from "./support/vite-project";

const SHARED_MARKER = "CREACT_SHARED_STATE_MARKER";

const RUNTIME_PACKAGE: Record<string, string> = {
  "node_modules/@getcreact/creact/package.json": JSON.stringify({
    name: "@getcreact/creact",
    type: "module",
    exports: {".": "./index.js", "./web": "./web/index.js"},
  }),
  "node_modules/@getcreact/creact/shared.js": `export const vars = {id: "${SHARED_MARKER}"};`,
  "node_modules/@getcreact/creact/index.js": `export {vars as runtimeVars} from "./shared.js";`,
  "node_modules/@getcreact/creact/web/index.js": `export {vars as webVars} from "../shared.js";`,
};

const IMPORT_RE = /(?:\bfrom\s*|\bimport\s*\(?\s*)["']([^"']+)["']/g;

function importedUrls(code: string, from: string): string[] {
  return [...code.matchAll(IMPORT_RE)].flatMap(([, specifier]) => (specifier === undefined ? [] : [new URL(specifier, from).href]));
}

async function servedModulesContaining(entry: string, marker: string): Promise<string[]> {
  const seen = new Set<string>([entry]);
  const frontier = [entry];
  const hits: string[] = [];
  for (let url = frontier.pop(); url !== undefined; url = frontier.pop()) {
    const code = await (await fetch(url)).text();
    if (code.includes(marker)) hits.push(url);

    for (const next of importedUrls(code, url)) {
      if (seen.has(next)) continue;

      seen.add(next);
      frontier.push(next);
    }
  }

  return hits;
}

describe("dev server runtime copies", () => {
  test("serves one copy of the runtime's modules to creact and creact/web", async () => {
    const dir = writeProject({
      ...RUNTIME_PACKAGE,
      "main.ts": `import {runtimeVars} from "@getcreact/creact";\nimport {webVars} from "@getcreact/creact/web";\nconsole.log(runtimeVars === webVars);`,
    });
    const dev = await startDevServer(dir, {runtimeJsEntry: "@getcreact/creact"});
    try {
      const copies = await servedModulesContaining(`${dev.origin}/main.ts`, SHARED_MARKER);

      expect(copies).toHaveLength(1);
    } finally {
      await dev.close();
      removeProject(dir);
    }
  }, 30_000);
});
