import {describe, expect, test} from "bun:test";

import {KNOWN_PROPS} from "../src/emit/prop-tables";
import {declarationsStyle, extract, styleOf} from "./support/extract";

const SHAPES: readonly (readonly [string, Record<string, string | number>])[] = [
  [
    "text-decoration: underline dotted red 2px",
    {
      textDecorationLine: "underline",
      textDecorationStyle: "dotted",
      textDecorationColor: "#ff0000",
      textDecorationThickness: 2,
    },
  ],
  [
    "text-decoration: none",
    {
      textDecorationLine: "none",
      textDecorationStyle: "solid",
      textDecorationColor: "currentColor",
      textDecorationThickness: "auto",
    },
  ],
  ["text-decoration-line: underline line-through", {textDecorationLine: "underline line-through"}],
  ["text-decoration-style: wavy", {textDecorationStyle: "wavy"}],
  ["text-decoration-thickness: 0.125rem", {textDecorationThickness: 2}],
  ["text-decoration-thickness: from-font", {textDecorationThickness: "from-font"}],
  ["text-underline-offset: 3px", {textUnderlineOffset: 3}],
  ["text-underline-offset: auto", {textUnderlineOffset: "auto"}],
  ["font-style: italic", {fontStyle: "italic"}],
  ["visibility: hidden", {visibility: "hidden"}],
  ["outline: 2px solid blue", {outlineStyle: "solid", outlineWidth: 2, outlineColor: "#0000ff"}],
  ["outline-width: thick", {outlineWidth: 5}],
  ["outline-style: auto", {outlineStyle: "auto"}],
  ["outline-offset: 0.25rem", {outlineOffset: 4}],
  ["object-fit: cover", {objectFit: "cover"}],
  ["object-position: 25% 75%", {objectPosition: "25% 75%"}],
  ["border-style: dashed", {borderStyle: "dashed"}],
  ["border-top-style: dotted", {borderTopStyle: "dotted"}],
  ["border-right-style: none", {borderRightStyle: "none"}],
  ["border-bottom-style: double", {borderBottomStyle: "double"}],
  ["border-left-style: solid", {borderLeftStyle: "solid"}],
  ["translate: 1rem 50%", {translate: "16px 50%"}],
  ["translate: none", {translate: "none"}],
  ["rotate: 0.25turn", {rotate: "90deg"}],
  ["rotate: z 30deg", {rotate: "30deg"}],
  ["rotate: 0 0 -1 30deg", {rotate: "-30deg"}],
  ["rotate: x 0deg", {rotate: "0deg"}],
  ["scale: 1.5", {scale: "1.5"}],
  ["scale: 1 2", {scale: "1 2"}],
  ["transform-origin: top left", {transformOrigin: "0% 0%"}],
  ["transform-origin: right bottom", {transformOrigin: "100% 100%"}],
  ["caret-color: red", {caretColor: "#ff0000"}],
  ["caret-color: auto", {caretColor: "auto"}],
  ["accent-color: #00ff00", {accentColor: "#00ff00"}],
  ["line-clamp: 3", {lineClamp: 3}],
  ["-webkit-line-clamp: 2", {lineClamp: 2}],
  ["white-space: pre-line", {whiteSpace: "pre-line"}],
  ["white-space: break-spaces", {whiteSpace: "break-spaces"}],
  ["word-break: break-all", {wordBreak: "break-all"}],
  ["overflow-wrap: anywhere", {overflowWrap: "anywhere"}],
  ["text-overflow: ellipsis", {textOverflow: "ellipsis"}],
  ["vertical-align: middle", {verticalAlign: "middle"}],
  ["user-select: none", {userSelect: "none"}],
  ["pointer-events: none", {pointerEvents: "none"}],
  ["touch-action: pan-x pan-y", {touchAction: "pan-x pan-y"}],
  ["overscroll-behavior: contain", {overscrollBehaviorX: "contain", overscrollBehaviorY: "contain"}],
  ["overscroll-behavior: auto none", {overscrollBehaviorX: "auto", overscrollBehaviorY: "none"}],
  ["overscroll-behavior-y: none", {overscrollBehaviorY: "none"}],
  ["scrollbar-width: thin", {scrollbarWidth: "thin"}],
  ["scrollbar-color: red blue", {scrollbarColor: "#ff0000 #0000ff"}],
  ["scrollbar-gutter: stable", {scrollbarGutter: "stable"}],
  ["scroll-behavior: smooth", {scrollBehavior: "smooth"}],
  ["backdrop-filter: blur(1rem) saturate(150%)", {backdropFilter: "blur(16px) saturate(1.5)"}],
  ["clip-path: inset(10px round 4px)", {clipPath: "inset(10px 10px 10px 10px round 4px 4px 4px 4px)"}],
  ["box-sizing: content-box", {boxSizing: "content-box"}],
  ["isolation: auto", {isolation: "auto"}],
  ["will-change: transform, opacity", {willChange: "transform, opacity"}],
  ["contain: paint", {contain: "paint"}],
  ["justify-self: center", {justifySelf: "center"}],
];

describe("registered style keys survive compilation", () => {
  test.each(SHAPES)("%s", (declaration, expected) => {
    const result = extract(`.x{${declaration}}`);

    expect(result.styles.x).toEqual(expected);
    expect(result.warnings).toEqual([]);
  });

  test("every emitted key is a known prop", () => {
    const emittedKeys = SHAPES.flatMap(([, expected]) => Object.keys(expected));

    expect(emittedKeys.filter((key) => !KNOWN_PROPS.has(key))).toEqual([]);
  });

  test("a later shorthand resets the longhands it covers", () => {
    expect(styleOf(".x{text-decoration-style: wavy} .x{text-decoration: underline}")).toEqual({
      textDecorationLine: "underline",
      textDecorationStyle: "solid",
      textDecorationColor: "currentColor",
      textDecorationThickness: "auto",
    });
  });

  test("outline: none sets the initial width and color", () => {
    expect(declarationsStyle("outline: none")).toEqual({outlineStyle: "none", outlineWidth: 3, outlineColor: "currentColor"});
  });
});

const RUNTIME_REJECTED: readonly (readonly [string, string])[] = [
  ["rotate: x 30deg", "rotate: only rotation about the z axis is supported"],
  ["rotate: y 10deg", "rotate: only rotation about the z axis is supported"],
  ["rotate: 1 1 0 45deg", "rotate: only rotation about the z axis is supported"],
  ["scale: 1 2 3", "scale: only 2D scales are supported"],
  ["translate: 1px 2px 3px", "translate: only 2D translations are supported"],
];

describe("values the runtime rejects are dropped with a reason", () => {
  test.each(RUNTIME_REJECTED)("%s", (declaration, reason) => {
    const result = extract(`.x{${declaration}}`);

    expect(result.styles.x).toEqual({});
    expect(result.warnings).toEqual([`[creact] test.css:1:4  .x { ${declaration} }  dropped: ${reason} [unsupported-value]`]);
  });
});

describe("@supports with registered keys", () => {
  test("a registered key holds", () => {
    const {styles} = extract(`@supports (touch-action: none) { .a { width: 1px; } }`);
    expect(styles.a).toEqual({width: 1});
  });

  test("not () around a registered key does not hold", () => {
    const {styles} = extract(`@supports not (scroll-behavior: smooth) { .a { width: 1px; } }`);
    expect(styles.a).toBeUndefined();
  });
});
