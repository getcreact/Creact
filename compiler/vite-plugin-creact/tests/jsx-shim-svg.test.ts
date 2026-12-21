import {describe, expect, test} from "bun:test";

import {rewriteJsxIntrinsics} from "../src/jsx/rewrite";

function rewrite(source: string): string | null {
  return rewriteJsxIntrinsics(source, "Icon.tsx")?.code ?? null;
}

describe("rewriteJsxIntrinsics inside <svg>", () => {
  test.each(["svg", "path", "circle", "rect", "line", "g", "clipPath", "mask"])("leaves <%s> for the svg primitive", (tag) => {
    expect(rewrite(`<${tag}>x</${tag}>;`)).toBeNull();
  });

  test("leaves HTML-named tags inside <svg> alone but rewrites them under <foreignObject>", () => {
    expect(rewrite(`<svg><a href="#x"><text>t</text></a><foreignObject><div>html</div></foreignObject></svg>;`)).toBe(
      `<svg><a href="#x"><text>t</text></a><foreignObject><box __crTag="div">html</box></foreignObject></svg>;`,
    );
  });

  test("leaves <text> inside <svg> alone", () => {
    expect(rewrite(`<svg><text>t</text></svg>;`)).toBeNull();
  });

  test("leaves HTML-named tags returned from a callback inside <svg> alone", () => {
    expect(rewrite(`<svg>{xs.map((x) => <a key={x} />)}</svg>;`)).toBeNull();
  });

  test("leaves HTML-named children of a component inside <svg> alone", () => {
    expect(rewrite(`<svg><Group><a /></Group></svg>;`)).toBeNull();
  });

  test("leaves <foreignObject> itself alone", () => {
    expect(rewrite(`<svg><foreignObject><p>x</p></foreignObject></svg>;`)).toBe(`<svg><foreignObject><text __crTag="p">x</text></foreignObject></svg>;`);
  });

  test("shields the children of an <svg> nested under <foreignObject>", () => {
    expect(rewrite(`<svg><foreignObject><div><svg><a /></svg></div></foreignObject></svg>;`)).toBe(`<svg><foreignObject><box __crTag="div"><svg><a /></svg></box></foreignObject></svg>;`);
  });

  test.each([
    [`<svg><Tooltip content={<div>hi</div>} /></svg>;`, `<svg><Tooltip content={<box __crTag="div">hi</box>} /></svg>;`],
    [`<svg><Label render={() => <span />} /></svg>;`, `<svg><Label render={() => <text __crTag="span" />} /></svg>;`],
    [`<svg><Ui.Tip {...{content: <p />}} /></svg>;`, `<svg><Ui.Tip {...{content: <text __crTag="p" />}} /></svg>;`],
  ])("rewrites JSX passed as a component prop: %s", (source, expected) => {
    expect(rewrite(source)).toBe(expected);
  });

  test("shields the children of an <svg> passed as a component prop", () => {
    expect(rewrite(`<svg><Tooltip content={<svg><a /></svg>} /></svg>;`)).toBeNull();
  });
});
