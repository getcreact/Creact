import {afterAll, describe, expect, test} from "bun:test";

import {createHash} from "node:crypto";
import path from "node:path";

import {withBase} from "../src/extract/base-url";
import {BuildUrlResolver, resolveBuildUrls} from "../src/extract/font-url-resolver";
import type {CrFontFace} from "../src/extract/types";
import {removeProject, writeProject} from "./support/vite-project";

const BUNDLED: Record<string, string> = {abc123: "assets/Brand-x1y2.woff2"};

const project = writeProject({
  "public/fonts/Brand.woff2": "",
  "public/fonts/My Font.woff2": "",
});

afterAll(() => removeProject(project));

function getFileName(referenceId: string): string {
  const fileName = BUNDLED[referenceId];
  if (fileName === undefined) throw new Error(`unknown asset ${referenceId}`);

  return fileName;
}

function resolver(base = "/", publicDir = path.join(project, "public")): BuildUrlResolver {
  return new BuildUrlResolver({getFileName}, {base, publicDir});
}

function publicPlaceholder(url: string): string {
  const hash = createHash("sha256").update(url).digest("hex").substring(0, 8);

  return `__VITE_PUBLIC_ASSET__${hash}__`;
}

function brand(...src: CrFontFace["src"]): CrFontFace {
  return {family: "Brand", weight: [400, 400], style: "normal", src};
}

describe("withBase", () => {
  test.each([
    ["", "./fonts/a.woff2"],
    ["./", "./fonts/a.woff2"],
    ["/app", "/app/fonts/a.woff2"],
    ["/app/", "/app/fonts/a.woff2"],
    ["https://cdn.example/x/", "https://cdn.example/x/fonts/a.woff2"],
  ])("base %p puts a font path at %p", (base, expected) => {
    expect([withBase(base, "/fonts/a.woff2"), withBase(base, "fonts/a.woff2")]).toEqual([expected, expected]);
  });
});

describe("BuildUrlResolver", () => {
  test("leaves a URL without placeholders alone", () => {
    expect(resolver().resolve("https://cdn.example/a.woff2")).toBe("https://cdn.example/a.woff2");
  });

  test("replaces a bundled asset placeholder with its file name under the base", () => {
    expect(resolver("/app/").resolve("__VITE_ASSET__abc123__")).toBe("/app/assets/Brand-x1y2.woff2");
  });

  test("keeps the postfix of a bundled asset placeholder", () => {
    expect(resolver().resolve("__VITE_ASSET__abc123__$_?#iefix__")).toBe("/assets/Brand-x1y2.woff2?#iefix");
  });

  test("returns null for an unknown asset reference", () => {
    expect(resolver().resolve("__VITE_ASSET__nope__")).toBeNull();
  });

  test("replaces a public asset placeholder with the public file under the base", () => {
    expect(resolver("./").resolve(publicPlaceholder("/fonts/Brand.woff2"))).toBe("./fonts/Brand.woff2");
  });

  test.each(["/fonts/My Font.woff2", "/fonts/My%20Font.woff2"])("finds a public file with a space through the hash of %p", (url) => {
    expect(resolver().resolve(publicPlaceholder(url))).toBe("/fonts/My Font.woff2");
  });

  test("returns null for an unknown public hash", () => {
    expect(resolver().resolve("__VITE_PUBLIC_ASSET__0000abcd__")).toBeNull();
  });

  test("returns null for a public placeholder when the public dir does not exist", () => {
    const missing = resolver("/", path.join(project, "no-such-dir"));

    expect(missing.resolve(publicPlaceholder("/fonts/Brand.woff2"))).toBeNull();
  });
});

describe("resolveBuildUrls", () => {
  function resolved(faces: CrFontFace[]): {faces: CrFontFace[]; warnings: string[]} {
    const warnings: string[] = [];
    const manifest = resolveBuildUrls({faces}, resolver(), (message) => warnings.push(message));

    return {faces: manifest.faces, warnings};
  }

  test("resolves url sources and passes local sources through in order", () => {
    const {faces, warnings} = resolved([brand({local: "Brand"}, {url: "__VITE_ASSET__abc123__"}, {url: "/plain.ttf"})]);

    expect(faces).toEqual([brand({local: "Brand"}, {url: "/assets/Brand-x1y2.woff2"}, {url: "/plain.ttf"})]);
    expect(warnings).toEqual([]);
  });

  test("drops a source with an unknown asset reference and warns", () => {
    const {faces, warnings} = resolved([brand({url: "__VITE_ASSET__nope__"}, {url: "__VITE_ASSET__abc123__"})]);

    expect(faces).toEqual([brand({url: "/assets/Brand-x1y2.woff2"})]);
    expect(warnings).toEqual([`@font-face "Brand": src entry __VITE_ASSET__nope__ skipped, its built URL could not be resolved`]);
  });

  test("drops a source with an unknown public hash and warns", () => {
    const {faces, warnings} = resolved([brand({url: "__VITE_PUBLIC_ASSET__0000abcd__"}, {local: "Brand"})]);

    expect(faces).toEqual([brand({local: "Brand"})]);
    expect(warnings).toEqual([`@font-face "Brand": src entry __VITE_PUBLIC_ASSET__0000abcd__ skipped, its built URL could not be resolved`]);
  });

  test("removes a face left without sources", () => {
    const other = {...brand({local: "Other"}), family: "Other"};

    expect(resolved([brand({url: "__VITE_ASSET__nope__"}), other]).faces).toEqual([other]);
  });
});
