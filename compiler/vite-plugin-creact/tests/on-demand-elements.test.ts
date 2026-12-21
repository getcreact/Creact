import {describe, expect, test} from "bun:test";

import {esbuildBundle} from "./support/app-bundle";
import {installedFeatures} from "./support/feature-run";
import {APP_PREAMBLE, markersIn, viteBundleCode} from "./support/on-demand-build";

const FEATURE_CODE: Readonly<Record<string, string>> = {
  dom: "class CrElement",
  forms: "form.requestSubmit(): the submitter is not a submit button",
  controls: "cr-range-thumb",
  select: "cr-select-popup",
  meters: "cr-meter-value",
  links: "has nowhere to go",
  dialog: "cr-backdrop",
  tooltips: "cr-tooltip-text",
};

const MINIFIED_MARKERS: Readonly<Record<string, string>> = {
  dom: "the tree is owned by React",
  dialog: "cr-backdrop",
  controls: "cr-range-thumb",
  handlers: "onGotPointerCapture",
};

const BOX_APP = `${APP_PREAMBLE}root.render({type: "box"});\n`;

const USES: readonly (readonly [source: string, features: readonly string[]])[] = [
  [`root.render({type: "box"});`, []],
  [`root.render({type: "box", props: {ref: (box) => console.log(box)}});`, ["dom", "handlers"]],
  [`export const where = (event) => event.target;`, ["dom", "handlers"]],
  [`export const page = () => document;`, ["dom", "handlers"]],
  [`root.render({type: "box", props: {onClick: console.log}});`, ["handlers"]],
  [`addEventListener("resize", console.log);`, ["handlers"]],
  [`root.render({type: "button"});`, ["forms", "handlers"]],
  [`root.render({type: "input"});`, ["controls", "forms", "handlers"]],
  [`root.render({type: "select"});`, ["forms", "handlers", "select"]],
  [`root.render({type: "progress"});`, ["meters"]],
  [`root.render({type: "box", props: {href: "/next"}});`, ["handlers", "links"]],
  [`root.render({type: "box", props: {htmlFor: "name"}});`, ["handlers", "labels"]],
  [`root.render({type: "dialog"});`, ["dialog", "handlers"]],
  [`root.render({type: "summary"});`, ["details", "handlers"]],
  [`root.render({type: "box", props: {title: "More"}});`, ["handlers", "tooltips"]],
];

describe("pay-for-use element features in buildAppBundle", () => {
  for (const [source, features] of USES) {
    test(`${source} ships ${features.join(" + ") || "no feature"}`, async () => {
      const code = await esbuildBundle(`${APP_PREAMBLE}${source}\n`);

      expect(installedFeatures(code)).toEqual([...features]);
      expect(markersIn(code, FEATURE_CODE).filter((name) => !features.includes(name))).toEqual([]);
    }, 30_000);
  }

  test("a production bundle leaves the dev diagnostics out", async () => {
    const code = await esbuildBundle(BOX_APP);

    expect(code).not.toContain("is never called: creact does not dispatch this event");
    expect(code).not.toContain("CreactDevOverlay");
  }, 30_000);
});

describe("pay-for-use element features in the vite build", () => {
  test("an app that uses none of them gets none of them", async () => {
    expect(markersIn(await viteBundleCode({"main.ts": BOX_APP}), MINIFIED_MARKERS)).toEqual([]);
  }, 30_000);

  test("an app with a ref and a dialog gets the DOM layer and the dialog", async () => {
    const main = `${APP_PREAMBLE}root.render({type: "dialog", props: {ref: console.log}});\n`;

    expect(markersIn(await viteBundleCode({"main.ts": main}), MINIFIED_MARKERS)).toEqual(["dialog", "dom", "handlers"]);
  }, 30_000);

  test("a dependency that renders a checkbox counts", async () => {
    const code = await viteBundleCode({
      "main.ts": `${APP_PREAMBLE}import {field} from "./field";\nroot.render(field);\n`,
      "field.ts": `export const field = {type: "input", props: {type: "checkbox"}};\n`,
    });

    expect(markersIn(code, MINIFIED_MARKERS)).toEqual(["controls", "handlers"]);
  }, 30_000);

  test("features.include bundles a feature the scan did not find", async () => {
    const code = await viteBundleCode({"main.ts": BOX_APP}, {features: {include: ["dialog"]}});

    expect(markersIn(code, MINIFIED_MARKERS)).toEqual(["dialog", "handlers"]);
  }, 30_000);
});
