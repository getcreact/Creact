import {describe, expect, test} from "bun:test";

import {diagnosticsOf} from "./support/declaration-diagnostics";
import {createAccumulator, extract} from "./support/extract";

function keyframesOf(css: string): ReturnType<typeof extract>["keyframes"] {
  return extract(css).keyframes;
}

describe("snapshotKeyframes", () => {
  test("emits names in sorted order", () => {
    const keyframes = keyframesOf(`
      @keyframes zed { from { opacity: 0; } to { opacity: 1; } }
      @keyframes alpha { from { opacity: 0; } to { opacity: 1; } }
      @keyframes mid { from { opacity: 0; } to { opacity: 1; } }
    `);

    expect(Object.keys(keyframes)).toEqual(["alpha", "mid", "zed"]);
  });

  test("sorts stops by offset and maps from/to to 0/1", () => {
    expect(keyframesOf("@keyframes a { to { opacity: 1; } 50% { opacity: 0.5; } from { opacity: 0; } }")).toEqual({
      a: {
        stops: [
          {offset: 0, props: {opacity: 0}},
          {offset: 0.5, props: {opacity: 0.5}},
          {offset: 1, props: {opacity: 1}},
        ],
      },
    });
  });

  test("copies the props of a grouped selector onto each offset", () => {
    expect(keyframesOf("@keyframes a { 0%, 100% { opacity: 0; } }")).toEqual({
      a: {
        stops: [
          {offset: 0, props: {opacity: 0}},
          {offset: 1, props: {opacity: 0}},
        ],
      },
    });
  });

  test("spells transforms like static transforms", () => {
    const keyframes = keyframesOf(`@keyframes a {
      from { transform: translate(1px, 2px) rotate(10deg) scale(2); }
      to { transform: translateX(3px) translateY(4px) scaleX(5) scaleY(6) matrix(1,2,3,4,5,6); }
    }`);

    expect(keyframes).toEqual({
      a: {
        stops: [
          {offset: 0, props: {transform: "translate(1px, 2px) rotate(10deg) scale(2, 2)"}},
          {offset: 1, props: {transform: "translateX(3px) translateY(4px) scaleX(5) scaleY(6) matrix(1, 2, 3, 4, 5, 6)"}},
        ],
      },
    });
  });

  test("emits layout properties like ordinary declarations", () => {
    const keyframes = keyframesOf("@keyframes grow { from { width: 10px; height: 0; top: 4px; margin-left: 2px; padding: 1px; } to { width: 50%; height: 100px; } }");

    expect(keyframes.grow?.stops).toEqual([
      {offset: 0, props: {width: 10, height: 0, top: 4, marginLeft: 2, paddingX: 1, paddingY: 1}},
      {offset: 1, props: {width: "50%", height: 100}},
    ]);
  });

  test("leaves out an empty keyframes rule", () => {
    expect(keyframesOf("@keyframes a { }")).toEqual({});
  });

  test("hands out a deep copy of its stops", () => {
    const accumulator = createAccumulator();
    accumulator.ingest("@keyframes a { from { opacity: 0; } to { opacity: 1; } }", "kf.css");
    const first = accumulator.snapshotKeyframes().a?.stops[0];
    if (first !== undefined) first.props.opacity = 99;

    expect(first?.props.opacity).toBe(99);
    expect(accumulator.snapshotKeyframes().a?.stops[0]?.props.opacity).toBe(0);
  });
});

describe("keyframes under conditions", () => {
  test("@keyframes inside a media query that never matches is not emitted", () => {
    expect(keyframesOf("@keyframes k { to { width: 2px; } } @media print { @keyframes k { to { width: 1px; } } }").k?.stops).toEqual([{offset: 1, props: {width: 2}}]);
  });

  test("@keyframes inside a conditional media query applies everywhere, with a warning", () => {
    const {keyframes, warnings} = extract("@media (min-width: 500px) { @keyframes k { to { width: 1px; } } }");

    expect(keyframes.k?.stops).toEqual([{offset: 1, props: {width: 1}}]);
    expect(diagnosticsOf(warnings)).toEqual(["approximated: @keyframes k inside @media is applied at every viewport size"]);
  });

  test("@keyframes outside any media query does not warn", () => {
    expect(extract("@keyframes k { to { width: 1px; } }").warnings).toEqual([]);
  });
});

describe("timing properties inside a keyframe stop", () => {
  test("animation-timing-function lands in its stop", () => {
    const keyframes = keyframesOf(
      "@keyframes k { from { opacity: 0; animation-timing-function: ease-in; } 50% { opacity: .5; animation-timing-function: linear(0, 0.3 50%, 1); } to { opacity: 1; } }",
    );

    expect(keyframes.k?.stops).toEqual([
      {offset: 0, props: {opacity: 0, animationTimingFunction: "ease-in"}},
      {offset: 0.5, props: {opacity: 0.5, animationTimingFunction: "linear(0, 0.3 50%, 1)"}},
      {offset: 1, props: {opacity: 1}},
    ]);
  });

  test("only the first easing of a list is kept", () => {
    const keyframes = keyframesOf("@keyframes k { from { animation-timing-function: steps(2, start), linear; } to { opacity: 1; } }");

    expect(keyframes.k?.stops[0]?.props).toEqual({animationTimingFunction: "steps(2, jump-start)"});
  });

  test("an invalid easing leaves no key and is reported once", () => {
    const result = extract("@keyframes k { from { opacity: 0; animation-timing-function: wobble; } to { opacity: 1; } }");

    expect(result.keyframes.k?.stops[0]?.props).toEqual({opacity: 0});
    expect(diagnosticsOf(result.warnings)).toEqual(["dropped: animation-timing-function: wobble [unsupported-value]"]);
  });

  test("other animation and transition properties are reported as ignored", () => {
    const result = extract("@keyframes k { from { opacity: 0; animation-name: other; transition-duration: 1s; transition: opacity 1s; } to { opacity: 1; } }");

    expect(result.keyframes.k?.stops[0]?.props).toEqual({opacity: 0});
    expect(diagnosticsOf(result.warnings)).toEqual([
      "dropped: animation-name: ignored inside @keyframes [animation]",
      "dropped: transition-duration: ignored inside @keyframes [transition]",
      "dropped: transition: ignored inside @keyframes [transition]",
    ]);
  });
});

describe("keyframes and variables", () => {
  test("a var() an element class redefines is read from :root, with a warning", () => {
    const {keyframes, warnings} = extract(":root { --c: 1px; } .a { --c: 5px; } @keyframes k { to { width: var(--c); } }");

    expect(keyframes.k?.stops).toEqual([{offset: 1, props: {width: 1}}]);
    expect(diagnosticsOf(warnings)).toEqual(["dropped: @keyframes k reads --c from :root only (element values of --c are ignored) [unsupported-value]"]);
  });

  test("a var() defined only on :root does not warn", () => {
    const {keyframes, warnings} = extract(":root { --c: 1px; } @keyframes k { to { width: var(--c); } }");

    expect(keyframes.k?.stops).toEqual([{offset: 1, props: {width: 1}}]);
    expect(warnings).toEqual([]);
  });
});
