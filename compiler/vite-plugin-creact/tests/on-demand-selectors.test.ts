import {describe, expect, test} from "bun:test";

import {esbuildBundle} from "./support/app-bundle";
import {missingFeatureError} from "./support/feature-run";
import {APP_PREAMBLE, viteBundleCode} from "./support/on-demand-build";
import {CARD_MAIN, cardBundle, createdProp, DESCENDANT_CSS, NESTED_CARD_MAIN, PLAIN_CSS, runStyledProject, STYLED_PREAMBLE} from "./support/styled-app";

const SELECTOR_MATCHER = "placeholder-shown";

const MEDIA_DESCENDANT_CSS = `${PLAIN_CSS}@media (min-width: 600px) { .dark .card { width: 30px; } }\n`;

const HEADING_MAIN = `${STYLED_PREAMBLE}root.render(jsx("h1", {className: "card", children: "Title"}));
`;

const RUNTIME_TAG_MAIN = HEADING_MAIN.replace(`"h1"`, `"H1".toLowerCase()`);

const CLASS_NAMED_LIKE_A_TAG_MAIN = CARD_MAIN.replace(`"card"`, `"card strong"`);

describe("the selector matcher in the vite build", () => {
  test("is left out when no rule and no tag needs it, and class rules still apply", async () => {
    const run = await runStyledProject(NESTED_CARD_MAIN, PLAIN_CSS);

    expect(run.code).not.toContain(SELECTOR_MATCHER);
    expect(createdProp(run, "width")).toContain(10);
    expect(run.errors).toEqual([]);
  }, 60_000);

  test("is bundled and applies when a rule looks at an ancestor", async () => {
    const run = await runStyledProject(NESTED_CARD_MAIN, DESCENDANT_CSS);

    expect(run.code).toContain(SELECTOR_MATCHER);
    expect(createdProp(run, "width")).toContain(30);
    expect(run.errors).toEqual([]);
  }, 60_000);

  test("is bundled when such a rule only exists inside @media", async () => {
    expect(await cardBundle(MEDIA_DESCENDANT_CSS)).toContain(SELECTOR_MATCHER);
  }, 30_000);

  test("is bundled and applies when the app renders a tag with a default style", async () => {
    const run = await runStyledProject(HEADING_MAIN, PLAIN_CSS);

    expect(run.code).toContain(SELECTOR_MATCHER);
    expect(createdProp(run, "fontWeight")).toContain(700);
    expect(run.errors).toEqual([]);
  }, 60_000);

  test("is left out when a class merely has the name of a tag", async () => {
    const code = await viteBundleCode({"main.ts": CLASS_NAMED_LIKE_A_TAG_MAIN, "app.css": PLAIN_CSS});

    expect(code).not.toContain(SELECTOR_MATCHER);
  }, 30_000);

  test("says so at run time when a tag name the scan could not see needs it", async () => {
    const run = await runStyledProject(RUNTIME_TAG_MAIN, PLAIN_CSS);

    expect(run.code).not.toContain(SELECTOR_MATCHER);
    expect(run.errors).toEqual([missingFeatureError("<h1>", "selectors")]);
  }, 60_000);

  test("is always bundled in development, where styles reload", async () => {
    expect(await cardBundle(PLAIN_CSS, "development")).toContain(SELECTOR_MATCHER);
  }, 30_000);
});

describe("the selector matcher in buildAppBundle", () => {
  test("is always bundled, because the styles are compiled elsewhere", async () => {
    expect(await esbuildBundle(`${APP_PREAMBLE}root.render({type: "box"});\n`)).toContain(SELECTOR_MATCHER);
  }, 30_000);
});
