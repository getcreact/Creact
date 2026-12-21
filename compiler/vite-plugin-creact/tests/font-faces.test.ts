import {describe, expect, test} from "bun:test";

import path from "node:path";
import {build, type Rollup} from "vite";

import creact from "../src/index";
import {FontFaceCollector} from "../src/extract/font-faces";
import {extract} from "./support/extract";
import {RUNTIME_ENTRY, removeProject, startDevServer, writeProject} from "./support/vite-project";

function collector(): FontFaceCollector {
  const faces = new FontFaceCollector();
  faces.ingest("@font-face { font-family: B; src: url(b.ttf); }", "/b.css");
  faces.ingest("@font-face { font-family: A; src: url(a.ttf); }", "/a.css");

  return faces;
}

function families(faces: FontFaceCollector, order?: readonly string[]): string[] {
  return faces.manifest(order).faces.map((face) => face.family);
}

describe("FontFaceCollector", () => {
  test("lists faces in insertion order when no order is given", () => {
    expect(families(collector())).toEqual(["B", "A"]);
  });

  test("follows the given order and skips ids it does not know", () => {
    expect(families(collector(), ["/a.css", "/missing.css", "/b.css"])).toEqual(["A", "B"]);
  });

  test("leaves out modules the order does not name", () => {
    expect(families(collector(), ["/a.css"])).toEqual(["A"]);
  });

  test("replaces the faces of a re-ingested module and forgets a removed one", () => {
    const faces = collector();
    faces.ingest("@font-face { font-family: B2; src: url(b2.ttf); }", "/b.css");
    faces.remove("/a.css");

    expect(families(faces)).toEqual(["B2"]);
  });

  test("an empty collector has an empty manifest", () => {
    expect(new FontFaceCollector().manifest()).toEqual({faces: []});
  });
});

test("the style extractor does not report @font-face as dropped", () => {
  expect(extract("@font-face { font-family: X; src: url(x.ttf); }").warnings).toEqual([]);
});

function assetJson(output: Rollup.RollupOutput, fileName: string): unknown {
  const asset = output.output.find((o) => o.fileName === fileName);
  if (asset?.type !== "asset") throw new Error(`missing asset ${fileName}`);

  return JSON.parse(String(asset.source));
}

async function buildFonts(files: Record<string, string>): Promise<{
  manifest: unknown;
  assets: string[];
}> {
  const dir = writeProject(files);
  try {
    const result = await build({
      root: dir,
      configFile: false,
      logLevel: "silent",
      plugins: [creact({runtimeJsEntry: RUNTIME_ENTRY})],
      build: {
        write: false,
        assetsInlineLimit: 0,
        rollupOptions: {input: path.join(dir, "main.ts")},
      },
    });
    const output = (Array.isArray(result) ? result[0] : result) as Rollup.RollupOutput;

    return {
      manifest: assetJson(output, "creact-fonts.json"),
      assets: output.output.map((o) => o.fileName),
    };
  } finally {
    removeProject(dir);
  }
}

describe("creact-fonts.json", () => {
  test("a build emits the faces with public and bundled urls resolved", async () => {
    const {manifest, assets} = await buildFonts({
      "main.ts": `import "./a.css";\nimport "./b.css";`,
      "a.css": `@font-face { font-family: Brand; src: url(/fonts/Brand.ttf), local("Brand"); font-weight: 400 700; }\n.a { width: 1px; }`,
      "b.css": `@font-face { font-family: Local; src: url(./fonts/Local.ttf); font-style: italic; unicode-range: U+30-39; }`,
      "public/fonts/Brand.ttf": "brand",
      "fonts/Local.ttf": "local",
    });
    const bundled = assets.find((name) => /(^|\/)Local[^/]*\.ttf$/.test(name));

    expect(bundled).toBeString();
    expect(manifest).toEqual({
      faces: [
        {
          family: "Brand",
          weight: [400, 700],
          style: "normal",
          src: [{url: "/fonts/Brand.ttf"}, {local: "Brand"}],
        },
        {
          family: "Local",
          weight: [400, 400],
          style: "italic",
          src: [{url: `/${bundled}`}],
          unicodeRange: [[48, 57]],
        },
      ],
    });
  }, 30_000);

  test("a build without faces still emits an empty manifest", async () => {
    const {manifest} = await buildFonts({
      "main.ts": `import "./a.css";`,
      "a.css": `.a { width: 1px; }`,
    });

    expect(manifest).toEqual({faces: []});
  }, 30_000);

  test("dev serves the manifest under the base", async () => {
    const dir = writeProject({
      "main.ts": `import "./a.css";`,
      "a.css": `@font-face { font-family: Brand; src: url(/fonts/Brand.ttf); }`,
      "public/fonts/Brand.ttf": "brand",
    });
    const dev = await startDevServer(dir, {}, {base: "/app/"});
    try {
      const response = await fetch(`${dev.origin}/app/creact-fonts.json`);

      expect(await response.json()).toEqual({
        faces: [
          {
            family: "Brand",
            weight: [400, 400],
            style: "normal",
            src: [{url: "/app/fonts/Brand.ttf"}],
          },
        ],
      });
    } finally {
      await dev.close();
      removeProject(dir);
    }
  }, 30_000);
});
