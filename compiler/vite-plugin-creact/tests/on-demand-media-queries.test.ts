import {describe, expect, test} from "bun:test";

import {esbuildBundle} from "./support/app-bundle";
import {APP_PREAMBLE} from "./support/on-demand-build";
import {cardBundle, MEDIA_CSS, PLAIN_CSS} from "./support/styled-app";

const MEDIA_QUERY_PARSER = "prefers-reduced-transparency";

describe("media queries in the vite build", () => {
  test("are left out when the compiled styles have no @media rule", async () => {
    expect(await cardBundle(PLAIN_CSS)).not.toContain(MEDIA_QUERY_PARSER);
  }, 30_000);

  test("are bundled when a stylesheet has an @media rule", async () => {
    expect(await cardBundle(MEDIA_CSS)).toContain(MEDIA_QUERY_PARSER);
  }, 30_000);

  test("are always bundled in development, where styles reload", async () => {
    expect(await cardBundle(PLAIN_CSS, "development")).toContain(MEDIA_QUERY_PARSER);
  }, 30_000);
});

describe("media queries in buildAppBundle", () => {
  test("are always bundled, because the styles are compiled elsewhere", async () => {
    expect(await esbuildBundle(`${APP_PREAMBLE}root.render({type: "box"});\n`)).toContain(MEDIA_QUERY_PARSER);
  }, 30_000);
});
