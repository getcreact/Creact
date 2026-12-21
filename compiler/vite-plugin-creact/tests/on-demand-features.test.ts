import {describe, expect, test} from "bun:test";

import {readFileSync} from "node:fs";
import path from "node:path";

import {FEATURE_USES, FEATURES, isReactPackageSource} from "../src/bundle/on-demand-features";
import {styleFeaturesOf} from "../src/bundle/style-features";
import type {CrCompiledStylesView} from "../src/bundle/types";
import {collectOnDemandUses, onDemandModules} from "../src/bundle/on-demand-selection";
import {RUNTIME_ENTRY} from "./support/vite-project";

function usesOf(code: string, file?: string): string[] {
  const used = new Set<string>();
  collectOnDemandUses(code, used, file);

  return [...used].sort();
}

function compiled(parts: Partial<CrCompiledStylesView>): CrCompiledStylesView {
  return {styles: {}, mq: {}, vars: {}, keyframes: {}, ...parts};
}

const PLAIN_TABLE = {card: {width: 10}};

const CONTEXT_TABLE = {".dark .card": {width: 30, _target: "card", _when: {up: []}}};

describe("feature detection", () => {
  test("ignores look-alike identifiers", () => {
    expect(usesOf(`<textinput preference={refs} retarget="x" subtitle formal dialogs documents />`)).toEqual([]);
  });

  test("skips the React packages, which never create host elements themselves", () => {
    const file = path.join("app", "node_modules", "react-reconciler", "cjs", "reconciler.js");

    expect(usesOf(`finishedWork.ref = null; var input = "dialog";`, file)).toEqual([]);
  });

  test("counts third-party packages", () => {
    const file = path.join("app", "node_modules", "ui-kit", "index.js");

    expect(usesOf(`jsx("dialog", {ref: forwarded});`, file)).toEqual(["dialog", "dom"]);
  });

  test("an event handler prop asks for event dispatch", () => {
    expect(usesOf(`<box onPointerDown={grab} />`)).toEqual(["handlers"]);
  });

  test("a word that merely starts with on asks for nothing", () => {
    expect(usesOf(`const once = online ? only : onward;`)).toEqual([]);
  });
});

describe("isReactPackageSource", () => {
  test.each(["react", "react-reconciler", "scheduler"])("is true for a file of %s", (name) => {
    expect(isReactPackageSource(path.join("app", "node_modules", name, "cjs", "index.js"))).toBe(true);
  });

  test("is true for a react chunk prebundled by vite", () => {
    expect(isReactPackageSource("/app/node_modules/.vite/deps/react.js")).toBe(true);
  });

  test("is false for a package that only starts with react", () => {
    expect(isReactPackageSource(path.join("app", "node_modules", "react-select", "x.js"))).toBe(false);
  });
});

describe("tags with a default style in the source scan", () => {
  test.each([
    "<h2>Title</h2>",
    `jsx("a", {href})`,
    "<b>bold</b>",
    ["const Tag = `h", "{level}`;"].join("$"),
    `createElement("h" + level)`,
    "const components = {code: Code, pre: Pre};",
    `<p className="lead" lang="en"><em>x</em></p>`,
  ])("are found in %s", (code) => {
    expect(FEATURE_USES.selectors.test(code)).toBe(true);
  });

  test.each([
    `<span className="strong mark">x</span>`,
    `jsx("span", {className: "hover:underline code"})`,
    `const width = "2em";`,
    "const a = b + i;",
    "const marker = prefix + codes.small_caps;",
    "threshold(hr2)",
    "const ins = del + samp;",
  ])("are not seen in %s", (code) => {
    expect(FEATURE_USES.selectors.test(code)).toBe(false);
  });
});

describe("styleFeaturesOf", () => {
  test.each<[string, Partial<CrCompiledStylesView>, string[]]>([
    ["plain class rules", {styles: PLAIN_TABLE}, []],
    ["an @media table", {styles: PLAIN_TABLE, mq: {"(min-width: 600px)": PLAIN_TABLE}}, ["mediaqueries"]],
    ["a rule that looks at an ancestor", {styles: CONTEXT_TABLE}, ["selectors"]],
    ["such a rule inside @media", {mq: {"(min-width: 600px)": CONTEXT_TABLE}}, ["mediaqueries", "selectors"]],
    ["a system colour", {styles: {card: {color: "var(--creact-sys-accentcolor)"}}}, ["systemvalues"]],
    ["a variable that reads an environment value", {vars: {inset: "var(--creact-env-safe-area-inset-top)"}}, ["systemvalues"]],
    ["a body rule", {styles: {"&body": {opacity: 1}}}, ["rootstyles"]],
    ["a :root rule", {styles: {"&:root": {opacity: 1}}}, ["rootstyles"]],
  ])("reads %s", (_name, parts, features) => {
    expect<readonly string[]>(styleFeaturesOf(compiled(parts))).toEqual(features);
  });
});

describe("feature gates", () => {
  const gateDir = path.join(path.dirname(RUNTIME_ENTRY), "reconciler", "on-demand");

  test.each([...FEATURES])("%s has a gate module in the runtime that installs it", (name) => {
    const gate = path.join(gateDir, `${name}.ts`);

    expect(readFileSync(gate, "utf8")).toContain("install");
    expect(onDemandModules(RUNTIME_ENTRY, process.platform).gateOf(gate)).toBe(name);
  });
});
