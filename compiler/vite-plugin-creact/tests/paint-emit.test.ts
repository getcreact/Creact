import {describe, expect, test} from "bun:test";

import {compileDeclarations} from "./support/declaration-diagnostics";

const SHAPES: readonly (readonly [string, Record<string, string | number>])[] = [
  ["border: 1px dashed red", {borderStyle: "dashed", borderWidth: 1, borderColor: "#ff0000"}],
  ["border: thick double #00f", {borderStyle: "double", borderWidth: 5, borderColor: "#0000ff"}],
  ["border: none", {borderStyle: "none", borderWidth: 3, borderColor: "currentColor"}],
  ["border-top: dotted", {borderTopStyle: "dotted", borderTopWidth: 3, borderTopColor: "currentColor"}],
  ["border-right: thin solid red", {borderRightStyle: "solid", borderRightWidth: 1, borderRightColor: "#ff0000"}],
  ["border-bottom: 2px hidden red", {borderBottomStyle: "hidden", borderBottomWidth: 2, borderBottomColor: "#ff0000"}],
  ["border-left: 4px groove #000", {borderLeftStyle: "groove", borderLeftWidth: 4, borderLeftColor: "#000000"}],
  ["border-style: ridge", {borderStyle: "ridge"}],
  [
    "border-style: solid dashed",
    {
      borderTopStyle: "solid",
      borderRightStyle: "dashed",
      borderBottomStyle: "solid",
      borderLeftStyle: "dashed",
    },
  ],
  [
    "border-style: none inset outset double",
    {
      borderTopStyle: "none",
      borderRightStyle: "inset",
      borderBottomStyle: "outset",
      borderLeftStyle: "double",
    },
  ],
  ["border-top-style: hidden", {borderTopStyle: "hidden"}],
  ["box-shadow: inset 1px 2px 3px 4px red", {boxShadow: "inset 1px 2px 3px 4px #ff0000"}],
  ["box-shadow: inset 0 0 2px #000, 0 1px 0 #fff", {boxShadow: "inset 0px 0px 2px 0px #000000, 0px 1px 0px 0px #ffffff"}],
  ["text-shadow: 1px 1px 2px red, 0 0 1px blue", {textShadow: "1px 1px 2px #ff0000, 0px 0px 1px #0000ff"}],
  [
    "filter: blur(2px) brightness(50%) contrast() hue-rotate(0.5turn) grayscale(1) invert(30%) opacity(.5) saturate(2) sepia()",
    {
      filter: "blur(2px) brightness(0.5) contrast(1) hue-rotate(180deg) grayscale(1) invert(0.3) opacity(0.5) saturate(2) sepia(1)",
    },
  ],
  ["filter: blur(0.5rem) drop-shadow(1px 2px 3px red)", {filter: "blur(8px) drop-shadow(1px 2px 3px #ff0000)"}],
  ["filter: none", {filter: "none"}],
  ["backdrop-filter: blur(4px) grayscale(100%)", {backdropFilter: "blur(4px) grayscale(1)"}],
  ["backdrop-filter: none", {backdropFilter: "none"}],
  ["background-image: linear-gradient(to top right, red, blue)", {backgroundImage: "linear-gradient(to top right, #ff0000, #0000ff)"}],
  ["background-image: repeating-linear-gradient(45deg, red 10% 20%, blue 12px)", {backgroundImage: "repeating-linear-gradient(45deg, #ff0000 10%, #ff0000 20%, #0000ff 12px)"}],
  ["background-image: radial-gradient(circle 20px at left 10px top, red, blue)", {backgroundImage: "radial-gradient(circle 20px at 10px top, #ff0000, #0000ff)"}],
  ["background-image: radial-gradient(ellipse closest-side, red, blue)", {backgroundImage: "radial-gradient(ellipse closest-side at center center, #ff0000, #0000ff)"}],
  ["background-image: radial-gradient(30% 40px at 10px 20%, red, blue)", {backgroundImage: "radial-gradient(ellipse 30% 40px at 10px 20%, #ff0000, #0000ff)"}],
  [
    "background-image: repeating-radial-gradient(circle farthest-side at right bottom, red, blue 10px)",
    {
      backgroundImage: "repeating-radial-gradient(circle farthest-side at right bottom, #ff0000, #0000ff 10px)",
    },
  ],
  ["background-image: conic-gradient(red, blue)", {backgroundImage: "conic-gradient(from 0deg at center center, #ff0000, #0000ff)"}],
  [
    "background-image: repeating-conic-gradient(from 0.125turn at 10% 20px, red 0deg 10deg, blue 25%)",
    {
      backgroundImage: "repeating-conic-gradient(from 45deg at 10% 20px, #ff0000 0deg, #ff0000 10deg, #0000ff 25%)",
    },
  ],
  ["background: linear-gradient(red, blue) #fff", {backgroundImage: "linear-gradient(to bottom, #ff0000, #0000ff)", backgroundColor: "#ffffff"}],
  ["clip-path: inset(10px 20% round 5px)", {clipPath: "inset(10px 20% 10px 20% round 5px 5px 5px 5px)"}],
  ["clip-path: inset(1px 2px 3px 4px)", {clipPath: "inset(1px 2px 3px 4px)"}],
  ["clip-path: circle(50% at left 10px top)", {clipPath: "circle(50% at 10px 0%)"}],
  ["clip-path: circle()", {clipPath: "circle(closest-side at 50% 50%)"}],
  ["clip-path: circle(farthest-side at right 25% bottom)", {clipPath: "circle(farthest-side at 75% 100%)"}],
  ["clip-path: ellipse(10px 20% at 30% 40%)", {clipPath: "ellipse(10px 20% at 30% 40%)"}],
  ["clip-path: polygon(0 0, 100% 0, 50% 100%)", {clipPath: "polygon(0px 0px, 100% 0px, 50% 100%)"}],
  ["clip-path: polygon(evenodd, 0 0, 1rem 0, 50% 100%)", {clipPath: "polygon(evenodd, 0px 0px, 16px 0px, 50% 100%)"}],
  ["clip-path: circle(4px) border-box", {clipPath: "circle(4px at 50% 50%)"}],
  ["clip-path: none", {clipPath: "none"}],
  ["object-fit: scale-down", {objectFit: "scale-down"}],
  ["object-position: center", {objectPosition: "50% 50%"}],
  ["object-position: top", {objectPosition: "50% 0%"}],
  ["object-position: 10px", {objectPosition: "10px 50%"}],
  ["object-position: bottom right", {objectPosition: "100% 100%"}],
  ["object-position: 1rem 30%", {objectPosition: "16px 30%"}],
  ["object-position: right 20% bottom 10%", {objectPosition: "80% 90%"}],
  ["object-position: left 10px top", {objectPosition: "10px 0%"}],
  ["object-position: top 5px left", {objectPosition: "0% 5px"}],
  ["visibility: collapse", {visibility: "collapse"}],
  ["isolation: isolate", {isolation: "isolate"}],
  ["mix-blend-mode: plus-lighter", {mixBlendMode: "plus-lighter"}],
  ["mix-blend-mode: color-dodge", {mixBlendMode: "color-dodge"}],
  ["accent-color: auto", {accentColor: "auto"}],
  ["accent-color: rgb(0 255 0)", {accentColor: "#00ff00"}],
];

const DROPS: readonly (readonly [string, string])[] = [
  [`box-shadow: ${Array(9).fill("0 0 1px red").join(", ")}`, "box-shadow: more than 8 shadows (the native limit) [shadow]"],
  [`text-shadow: ${Array(9).fill("0 0 1px red").join(", ")}`, "text-shadow: more than 8 shadows (the native limit) [shadow]"],
  ["box-shadow: 0 0 4px", "box-shadow: shadow color: currentColor is not supported [shadow]"],
  ["text-shadow: inset 1px 1px red", "text-shadow: inset is not valid for text-shadow [shadow]"],
  ["filter: url(#a)", "filter: url() filters are not supported [filter]"],
  ["filter: blur(2px) url(#a)", "filter: url() filters are not supported [filter]"],
  ["backdrop-filter: url(#a)", "backdrop-filter: url() filters are not supported [filter]"],
  ["background-image: linear-gradient(red, 30%, blue)", "background-image: color interpolation hints (a bare position between two stops) are not supported [gradient]"],
  ["background-image: conic-gradient(red, 20deg, blue)", "background-image: color interpolation hints (a bare position between two stops) are not supported [gradient]"],
  ["background-image: linear-gradient(in oklch, red, blue)", "background-image: gradient color interpolation (`in <colorspace>`) is not supported [gradient]"],
  ["background-image: url(a.png)", "background-image: url() images are not supported [gradient]"],
  ["background: url(a.png)", "background: url() images are not supported [gradient]"],
  ["background-image: linear-gradient(red, blue), linear-gradient(red, blue)", "background-image: multiple background layers are not supported [gradient]"],
  ["background: linear-gradient(red, blue), #fff", "background: multiple background layers are not supported [gradient]"],
  [`background-image: linear-gradient(90deg, ${Array(33).fill("red").join(", ")})`, "background-image: more than 32 color stops [gradient]"],
  ["background-image: -webkit-linear-gradient(red, blue)", "background-image: vendor-prefixed gradients are not supported (use the unprefixed form) [gradient]"],
  ["background-image: linear-gradient(red calc(10% + 2px), blue)", "background-image: calc() color stop positions are not supported [gradient]"],
  ["background-image: linear-gradient(currentColor, red)", "background-image: color stop: currentColor is not supported [gradient]"],
  ["background-image: radial-gradient(circle at right 10px top, red, blue)", "background-image: position offsets from right in px are not supported (use a percentage) [gradient]"],
  ["clip-path: url(#c)", "clip-path: only inset(), circle(), ellipse() and polygon() are supported [unsupported-value]"],
  ["clip-path: padding-box", "clip-path: only inset(), circle(), ellipse() and polygon() are supported [unsupported-value]"],
  ['clip-path: path("M0 0")', "clip-path: only inset(), circle(), ellipse() and polygon() are supported [unsupported-value]"],
  ["clip-path: rect(1px 2px 3px 4px)", "clip-path: only inset(), circle(), ellipse() and polygon() are supported [unsupported-value]"],
  ["clip-path: xywh(1px 2px 3px 4px)", "clip-path: only inset(), circle(), ellipse() and polygon() are supported [unsupported-value]"],
  ["object-position: right 10px bottom", "object-position: offsets from right in px are not supported (use a percentage) [unsupported-value]"],
  ["object-fit: banana", "object-fit: unrecognized value [unsupported-value]"],
];

describe("paint emit shapes", () => {
  test.each(SHAPES)("%s", (declaration, style) => {
    expect(compileDeclarations(declaration)).toEqual({style, diagnostics: []});
  });
});

describe("paint drop reasons", () => {
  test.each(DROPS)("%s", (declaration, reason) => {
    expect(compileDeclarations(declaration)).toEqual({style: {}, diagnostics: [`dropped: ${reason}`]});
  });
});

describe("paint approximations", () => {
  test("a non-default clip-path reference box keeps the shape", () => {
    expect(compileDeclarations("clip-path: circle(1px) padding-box")).toEqual({
      style: {clipPath: "circle(1px at 50% 50%)"},
      diagnostics: ["approximated: clip-path: the padding-box reference box is approximated as border-box"],
    });
  });

  test("elliptical inset() corners keep the horizontal radius", () => {
    expect(compileDeclarations("clip-path: inset(1px round 2px / 5px)")).toEqual({
      style: {clipPath: "inset(1px 1px 1px 1px round 2px 2px 2px 2px)"},
      diagnostics: ["approximated: clip-path: elliptical inset() corners are approximated with the horizontal radius"],
    });
  });
});
