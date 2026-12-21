import {describe, expect, test} from "bun:test";
import path from "node:path";
import type {InlineConfig} from "vite";

import {buildProject, removeProject, startDevServer, writeProject} from "./support/vite-project";

type CrTable = Record<string, Record<string, unknown>>;

const DEFAULT_INDEX: InlineConfig = {build: {rollupOptions: {input: undefined}}};

const SCRIPT = `<script type="module" src="/main.ts"></script>`;

const LINK = `<link rel="stylesheet" href="/a.css">`;

function htmlInput(dir: string): InlineConfig {
  return {build: {rollupOptions: {input: {main: path.join(dir, "index.html")}}}};
}

function defaultIndex(): InlineConfig {
  return DEFAULT_INDEX;
}

function page(head: string, body: string): string {
  return `<html><head>${head}</head><body>${body}</body></html>`;
}

const SCRIPT_THEN_LINK = {
  "index.html": page("", `${SCRIPT}${LINK}`),
  "main.ts": `import "./b.css";\n`,
  "a.css": `.x { width: 1px; }`,
  "b.css": `.x { width: 2px; }`,
};

const LINK_THEN_SCRIPT = {...SCRIPT_THEN_LINK, "index.html": page(LINK, SCRIPT)};

async function devStyles(files: Record<string, string>, config: (dir: string) => InlineConfig): Promise<CrTable> {
  const dir = writeProject(files);
  const dev = await startDevServer(dir, {}, config(dir));
  try {
    const response = await fetch(`${dev.origin}/creact-styles.json`);

    return (await response.json()) as CrTable;
  } finally {
    await dev.close();
    removeProject(dir);
  }
}

describe("dev css graph", () => {
  test("crawls an html rollupOptions.input through its module scripts", async () => {
    const files = {"index.html": page("", SCRIPT), "main.ts": `import "./a.css";\n`, "a.css": `.x { width: 1px; }`};

    expect((await devStyles(files, htmlInput)).x).toEqual({width: 1});
  }, 30_000);

  test("serves a stylesheet link in the default index.html", async () => {
    const files = {"index.html": page(LINK, SCRIPT), "main.ts": "", "a.css": `.x { width: 1px; }`};

    expect((await devStyles(files, defaultIndex)).x).toEqual({width: 1});
  }, 30_000);

  test("lets a stylesheet link after the script win over the script's css", async () => {
    expect((await devStyles(SCRIPT_THEN_LINK, defaultIndex)).x).toEqual({width: 1});
  }, 30_000);

  test.each([
    ["a script then a link", SCRIPT_THEN_LINK],
    ["a link then a script", LINK_THEN_SCRIPT],
  ])(
    "cascades %s in document order like build",
    async (_order, files) => {
      const built = await buildProject(files, {}, DEFAULT_INDEX);

      expect((await devStyles(files, htmlInput)).x).toEqual(built.styles.x);
    },
    30_000,
  );
});
