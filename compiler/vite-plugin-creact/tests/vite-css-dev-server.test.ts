import {describe, expect, test} from "bun:test";
import {writeFileSync} from "node:fs";
import path from "node:path";
import {type InlineConfig, normalizePath} from "vite";

import {captureLogger} from "./support/logger";
import {type CrDevServer, removeProject, startDevServer, writeProject} from "./support/vite-project";

type CrTable = Record<string, Record<string, unknown>>;

async function withDevServer(files: Readonly<Record<string, string>>, extra: InlineConfig, run: (dev: CrDevServer, dir: string) => Promise<void>): Promise<void> {
  const dir = writeProject(files);
  const dev = await startDevServer(dir, {}, extra);
  try {
    await run(dev, dir);
  } finally {
    await dev.close();
    removeProject(dir);
  }
}

async function fetchTable(url: string): Promise<CrTable> {
  return (await (await fetch(url)).json()) as CrTable;
}

describe("vite css pipeline on the dev server", () => {
  test("the styles endpoint honors base and serves the whole @import graph", async () => {
    const files = {"main.ts": `import "./a.css";`, "a.css": `@import "./b.css";\n.a { width: 1px; }`, "b.css": `.b { width: 2px; }`};
    await withDevServer(files, {base: "/app/"}, async (dev) => {
      expect(await fetchTable(`${dev.origin}/app/creact-styles.json`)).toEqual({a: {width: 1, _rank: 2}, b: {width: 2, _rank: 1}});
    });
  }, 30_000);

  test("serving the tables reports each dropped declaration once", async () => {
    const warnings: string[] = [];
    const customLogger = captureLogger((level, message) => {
      if (level === "warn") warnings.push(message);
    });
    await withDevServer({"main.ts": `import "./a.css";`, "a.css": `.a { position: absolute; inset: 2ex; }`}, {customLogger}, async (dev) => {
      await fetch(`${dev.origin}/creact-styles.json`);
      await fetch(`${dev.origin}/creact-styles-mq.json`);

      expect(warnings.filter((warning) => /a\.css:1:26 {2}\.a \{ inset: 2ex \}/.test(warning))).toHaveLength(1);
      expect(warnings.filter((warning) => warning.includes("dropped 1 unsupported features"))).toHaveLength(1);
    });
  }, 30_000);

  test("an edited css file replaces its old rules even under a new query", async () => {
    await withDevServer({"main.ts": `import "./a.css";`, "a.css": `.old { width: 1px; }`}, {}, async (dev, dir) => {
      await dev.server.transformRequest("/main.ts");
      await dev.server.transformRequest("/a.css");
      writeFileSync(path.join(dir, "a.css"), `.new { width: 2px; }`);
      await dev.server.transformRequest("/a.css?t=123");

      expect(await fetchTable(`${dev.origin}/creact-styles.json`)).toEqual({new: {width: 2}});
    });
  }, 30_000);

  test("css no longer imported leaves the table", async () => {
    const files = {"main.ts": `import "./a.css";`, "a.css": `.gone { width: 1px; }`, "b.css": `.kept { width: 2px; }`};
    await withDevServer(files, {}, async (dev, dir) => {
      await dev.server.transformRequest("/main.ts");
      await dev.server.transformRequest("/a.css");
      writeFileSync(path.join(dir, "main.ts"), `import "./b.css";`);
      dev.server.moduleGraph.onFileChange(normalizePath(path.join(dir, "main.ts")));

      expect(await fetchTable(`${dev.origin}/creact-styles.json`)).toEqual({kept: {width: 2}});
    });
  }, 30_000);
});
