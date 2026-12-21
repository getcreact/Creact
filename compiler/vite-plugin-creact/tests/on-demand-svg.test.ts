import {describe, expect, test} from "bun:test";

import {missingFeatureError} from "./support/feature-run";
import {cardBundle, PLAIN_CSS, runStyledProject, STYLED_PREAMBLE} from "./support/styled-app";

const VECTOR_TREE = "only draws inside an <svg>";

const DRAWING_MAIN = `${STYLED_PREAMBLE}const dot = jsx("circle", {cx: 5, cy: 5, r: 4});
root.render(jsx("svg", {viewBox: "0 0 10 10", children: dot}));
`;

const RUNTIME_DRAWING_MAIN = DRAWING_MAIN.replace(`jsx("svg"`, `jsx("SVG".toLowerCase()`);

describe("svg in the vite build", () => {
  test("is left out of an app that draws none", async () => {
    expect(await cardBundle(PLAIN_CSS)).not.toContain(VECTOR_TREE);
  }, 30_000);

  test("is bundled and draws markup when the app renders an <svg>", async () => {
    const run = await runStyledProject(DRAWING_MAIN, PLAIN_CSS);

    expect(run.code).toContain(VECTOR_TREE);
    expect(run.created.map((node) => String(node.props.markup))).toContainEqual(expect.stringContaining("<circle"));
    expect(run.errors).toEqual([]);
  }, 60_000);

  test("says so at run time when the scan could not see the <svg>", async () => {
    const run = await runStyledProject(RUNTIME_DRAWING_MAIN, PLAIN_CSS);

    expect(run.code).not.toContain(VECTOR_TREE);
    expect(run.errors).toEqual([missingFeatureError("<svg>", "svg")]);
  }, 60_000);
});
