import {describe, expect, test} from "bun:test";

import {BUILT_RUNTIME_ENTRY, viteBundleCode} from "./support/on-demand-build";
import {DESCENDANT_CSS, createdProp, NESTED_CARD_MAIN, PLAIN_CSS, runStyledProject, STYLED_PREAMBLE, updatedProp} from "./support/styled-app";

const ANCESTOR_WATCH_LISTS = "dependentsByClass";

const SELECTOR_MATCHER = "placeholder-shown";

const RECLASSED_MAIN = `${STYLED_PREAMBLE}const card = jsx("box", {className: "card"});
const page = (className) => jsx("box", {className, children: card});
root.render(page("light"));
setTimeout(() => root.render(page("dark")), 0);
`;

function readableBundle(css: string): Promise<string> {
  return viteBundleCode({"main.ts": NESTED_CARD_MAIN, "app.css": css}, {runtimeJsEntry: BUILT_RUNTIME_ENTRY}, {build: {minify: false}});
}

describe("the lists of elements that watch their ancestors in the vite build", () => {
  test("are left out when no rule and no tag needs the selector matcher", async () => {
    expect(await readableBundle(PLAIN_CSS)).not.toContain(ANCESTOR_WATCH_LISTS);
  }, 30_000);

  test("are bundled with the selector matcher", async () => {
    expect(await readableBundle(DESCENDANT_CSS)).toContain(ANCESTOR_WATCH_LISTS);
  }, 30_000);

  test("restyle a descendant when its ancestor gets the class a rule looks at", async () => {
    const run = await runStyledProject(RECLASSED_MAIN, DESCENDANT_CSS);

    expect(createdProp(run, "width")).not.toContain(30);
    expect(updatedProp(run, "width")).toContain(30);
    expect(run.errors).toEqual([]);
  }, 60_000);

  test("leave a plain app restyling nothing when an ancestor changes class", async () => {
    const run = await runStyledProject(RECLASSED_MAIN, PLAIN_CSS);

    expect(run.code).not.toContain(SELECTOR_MATCHER);
    expect(run.updated).toEqual([]);
    expect(run.errors).toEqual([]);
  }, 60_000);
});
