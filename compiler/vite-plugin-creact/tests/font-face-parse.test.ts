import {describe, expect, test} from "bun:test";

import {parseFontFaces} from "../src/extract/font-face-parse";
import type {CrFontFace} from "../src/extract/types";

function faceWith(descriptors: string): string {
  return `@font-face { font-family: A; src: url(a.woff2); ${descriptors} }`;
}

describe("parseFontFaces", () => {
  test("collects family, weight range, style, every src in order and unicode-range", () => {
    const faces = parseFontFaces(`
      @font-face {
        font-family: "Brand";
        src: url(/fonts/Brand-Bold.woff2) format("woff2") tech(variations),
          local("Segoe UI Bold"), local(Arial), url("/fonts/Brand-Bold.ttf") format("truetype");
        font-weight: 400 700;
        font-style: normal;
        unicode-range: U+0020-007E, U+00A?, U+20AC;
        font-display: swap;
      }
    `);

    expect(faces).toEqual([
      {
        family: "Brand",
        weight: [400, 700],
        style: "normal",
        src: [{url: "/fonts/Brand-Bold.woff2"}, {local: "Segoe UI Bold"}, {local: "Arial"}, {url: "/fonts/Brand-Bold.ttf"}],
        unicodeRange: [
          [32, 126],
          [160, 175],
          [8364, 8364],
        ],
      },
    ]);
  });

  test("defaults a missing weight and style and leaves unicodeRange out", () => {
    expect(parseFontFaces("@font-face { font-family: A; src: url(a.ttf); }")).toEqual([{family: "A", weight: [400, 400], style: "normal", src: [{url: "a.ttf"}]}]);
  });

  test.each([
    ["bold", 700, 700],
    ["normal bold", 400, 700],
    ["300", 300, 300],
    ["900 100", 100, 900],
    ["1200", 1000, 1000],
  ])("reads font-weight: %s as %d to %d", (weight, lightest, boldest) => {
    expect(parseFontFaces(faceWith(`font-weight: ${weight};`))[0]?.weight).toEqual([lightest, boldest]);
  });

  test.each<[string, CrFontFace["style"]]>([
    ["italic", "italic"],
    ["oblique 10deg 20deg", "oblique"],
    ["oblique", "oblique"],
  ])("reads font-style: %s as %s", (style, expected) => {
    expect(parseFontFaces(faceWith(`font-style: ${style};`))[0]?.style).toBe(expected);
  });

  test("uses the last of a repeated descriptor", () => {
    const [parsed] = parseFontFaces(faceWith("font-weight: 300; font-weight: 600; unicode-range: U+41; unicode-range: U+61-7A;"));

    expect(parsed?.weight).toEqual([600, 600]);
    expect(parsed?.unicodeRange).toEqual([[0x61, 0x7a]]);
  });

  test("keeps faces in CSS order, duplicates and nested blocks included", () => {
    const faces = parseFontFaces(`
      @font-face { font-family: A; src: url(1.ttf); }
      @media (min-width: 1px) { @font-face { font-family: B; src: url(2.ttf); } }
      @supports (display: grid) { @font-face { font-family: C; src: url(3.ttf); } }
      @layer base { @font-face { font-family: A; src: url(4.ttf); } }
    `);

    expect(faces.map((face) => [face.family, face.src])).toEqual([
      ["A", [{url: "1.ttf"}]],
      ["B", [{url: "2.ttf"}]],
      ["C", [{url: "3.ttf"}]],
      ["A", [{url: "4.ttf"}]],
    ]);
  });

  test("returns the valid face next to rules with syntax errors", () => {
    const faces = parseFontFaces(`
      .broken { color: ; width: }
      @font-face { font-family: A; src: url(a.ttf); }
      .also-broken {{ }
    `);

    expect(faces.map((face) => face.family)).toEqual(["A"]);
  });

  test("discards a face without a family or without a usable source", () => {
    const faces = parseFontFaces(`
      @font-face { src: url(a.ttf); }
      @font-face { font-family: NoSource; }
      @font-face { font-family: Kept; src: local(Arial); }
    `);

    expect(faces).toEqual([{family: "Kept", weight: [400, 400], style: "normal", src: [{local: "Arial"}]}]);
  });

  test("returns nothing for a stylesheet without @font-face", () => {
    expect(parseFontFaces(".a { font-family: A; }")).toEqual([]);
  });
});
