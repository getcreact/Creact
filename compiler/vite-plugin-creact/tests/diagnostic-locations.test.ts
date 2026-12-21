import {describe, expect, test} from "bun:test";
import {join} from "node:path";

import {parseSheet} from "../src/cascade/stylesheet";
import type {CrVariantPseudo} from "../src/types";
import {diagnosedSheet, locatedWarnings} from "./support/diagnostics";
import {createAccumulator, extract} from "./support/extract";
import {captureLogger} from "./support/logger";

describe("findings carry their location by default", () => {
  test("a dropped property names file:line:col, selector and declaration", () => {
    expect(locatedWarnings(`.a {\n  color: red;\n  float: left;\n}`)).toEqual(["[creact] src/a.css:3:3  .a { float: left }  dropped: float is not supported [unsupported-prop]"]);
  });

  test("keys the runtime consumes are not reported", () => {
    expect(diagnosedSheet(`.a { clip-path: none; isolation: auto; object-fit: fill; }`).warnings).toEqual([]);
  });

  test("dropped units and unresolved variables report the declaration", () => {
    expect(locatedWarnings(`.a {\n  width: 2ex;\n  color: var(--missing);\n}`)).toEqual([
      '[creact] src/a.css:2:3  .a { width: 2ex }  dropped: width: unsupported unit "ex" [unsupported-unit]',
      "[creact] src/a.css:3:3  .a { color: var(--missing) }  dropped: color is not supported [unresolved-var]",
    ]);
  });

  test("nested rules report their own selector and line", () => {
    expect(locatedWarnings(`.a {\n  color: red;\n  &:hover {\n    float: left;\n  }\n}`)).toEqual([
      "[creact] src/a.css:4:5  &:hover { float: left }  dropped: float is not supported [unsupported-prop]",
    ]);
  });

  test("approximations are reported", () => {
    expect(locatedWarnings(`.g {\n  display: grid;\n}`)).toEqual([
      "[creact] src/a.css:2:3  .g { display: grid }  approximated: display: grid is laid out as a single-column stack (no grid tracks, placement or spans; justify-items/justify-self align items across it)",
    ]);
  });

  test("dropped selectors and at-rules are reported with their line", () => {
    expect(locatedWarnings(`.a { color: red; }\n.b:visited { color: blue; }\n@counter-style x { system: cyclic; }\n@page { margin: 1cm; }`)).toEqual([
      "[creact] src/a.css:2:1  .b:visited  dropped: selector dropped: pseudo-class :visited never matches in creact [unsupported-rule]",
      "[creact] src/a.css:3:1  @counter-style x  dropped: @counter-style rules are not applied (no list markers at runtime) [unsupported-rule]",
      "[creact] src/a.css:4:1  @page  dropped: @page rules are not applied (no paged media) [unsupported-rule]",
    ]);
  });

  test("a generated pseudo-element with content is reported", () => {
    expect(locatedWarnings(`.a::before { content: "x"; color: red; }`)).toEqual([
      "[creact] src/a.css:1:1  .a::before  dropped: selector dropped: ::before generated content is not supported (creact has no generated boxes; render a real element instead) [unsupported-rule]",
    ]);
  });

  test("a generated pseudo-element without content is not reported", () => {
    expect(diagnosedSheet(`.a::after { color: red; }`).warnings).toEqual([]);
  });

  test("a stray closing brace is reported as skipped invalid CSS", () => {
    expect(locatedWarnings(`.a { color: red; }\n.b { color: blue; } }\n.c { width: 1px; }`)).toEqual([
      "[creact] src/a.css:2:21  dropped: invalid CSS skipped by the parser: Invalid empty selector [unsupported-rule]",
    ]);
  });

  test("invalid CSS does not lose the rest of the file", () => {
    expect(extract(`.a { color: red; } } .c { width: 1px; }`).styles.a).toEqual({color: "#ff0000"});
  });

  test("keyframe drops name the @keyframes rule", () => {
    expect(locatedWarnings(`\n@keyframes k { from { opacity: 0; animation-duration: 2s; } }`)).toEqual([
      "[creact] src/a.css:2:1  @keyframes k  dropped: animation-duration: ignored inside @keyframes [animation]",
    ]);
  });

  test("absolute paths are printed relative to the root", () => {
    const repoRoot = join(import.meta.dir, "../../..");
    const warnings: string[] = [];
    const accumulator = createAccumulator();
    accumulator.setLogger(captureLogger((_level, message) => warnings.push(message)));
    accumulator.setRoot(join(repoRoot, "app"));
    accumulator.ingest(`.a { float: left; }`, join(repoRoot, "app", "src", "x.css"));
    accumulator.snapshot();

    expect(warnings).toEqual(["[creact] src/x.css:1:6  .a { float: left }  dropped: float is not supported [unsupported-prop]"]);
  });
});

describe("rule locations", () => {
  test("declarations after a nested rule report their own line", () => {
    expect(locatedWarnings(`.a {\n  &:hover { width: 1px }\n  float: left;\n  .b & { float: right }\n}`)).toEqual([
      "[creact] src/a.css:3:3  .a { float: left }  dropped: float is not supported [unsupported-prop]",
      "[creact] src/a.css:4:10  .b & { float: right }  dropped: float is not supported [unsupported-prop]",
    ]);
  });

  test("a rule inside @starting-style reports its own line", () => {
    expect(locatedWarnings(`\n@starting-style {\n  .a { float: left }\n}`)).toEqual(["[creact] src/a.css:3:8  .a { float: left }  dropped: float is not supported [unsupported-prop]"]);
  });

  test("a pseudo-element inside @starting-style is dropped with a reason", () => {
    expect(locatedWarnings(`@starting-style { .f::placeholder { color: red } }`)).toEqual([
      "[creact] src/a.css:1:19  .f::placeholder  dropped: selector dropped: ::placeholder has no entry transition, so @starting-style does not apply to it [unsupported-rule]",
    ]);
  });

  test("an unsupported @media query names the rule, not a line in the message", () => {
    expect(locatedWarnings(`.a { color: red }\n@media (scan: interlace) { .a { color: blue } }`)).toEqual([
      "[creact] src/a.css:2:1  @media (scan: interlace)  dropped: @media has an unsupported query that never matches (only width/height in px, rem or em, aspect-ratio, orientation, resolution, hover, any-hover, pointer, any-pointer and the prefers-*/forced-colors preferences) [unsupported-rule]",
    ]);
  });

  test("variable-only rules on dropped selectors are silent", () => {
    expect(diagnosedSheet(`.a::before { --x: 1 }\n.b:visited { --x: 1 }`).warnings).toEqual([]);
  });
});

describe("system values keep the written source", () => {
  test("positions after AccentColor on the same line are not shifted", () => {
    expect(locatedWarnings(`.a {\n  color: AccentColor; float: left;\n}`)).toEqual(["[creact] src/a.css:2:23  .a { float: left }  dropped: float is not supported [unsupported-prop]"]);
  });

  test("a finding quotes the declaration as written", () => {
    expect(locatedWarnings(`.a {\n  border: 2ex solid AccentColor;\n}`)).toEqual([
      "[creact] src/a.css:2:3  .a { border: 2ex solid AccentColor }  dropped: border: runtime variables are not supported here [unresolved-var]",
    ]);
  });

  test("an env() call over several lines keeps later line numbers", () => {
    expect(locatedWarnings(`.a {\n  padding-top: env(\n    safe-area-inset-top\n  );\n  float: left;\n}`)).toEqual([
      "[creact] src/a.css:5:3  .a { float: left }  dropped: float is not supported [unsupported-prop]",
    ]);
  });

  test("attribute values and url() arguments named like a system color survive", () => {
    expect(locatedWarnings(`.a[data-tone=accentcolor] { background: url(img/accentcolor.png) }`)).toEqual([
      "[creact] src/a.css:1:29  .a[data-tone=accentcolor] { background: url(img/accentcolor.png) }  dropped: background: url() images are not supported [gradient]",
    ]);
  });
});

describe("parser recovery", () => {
  test("skipped CSS is reported at the bad token", () => {
    expect(locatedWarnings(`.a { color: red; }\n.b$x { color: red }`)).toEqual([
      "[creact] src/a.css:2:3  dropped: invalid CSS skipped by the parser: Unexpected token Delim('$') [unsupported-rule]",
    ]);
  });

  test("an error inside the compiler is thrown, not reported as a parse failure", () => {
    const variantPseudos = {
      has: () => {
        throw new Error("walker bug");
      },
    } as unknown as ReadonlySet<CrVariantPseudo>;
    const conv = {rootFontSizePx: 16, emFontSizePx: 16, viewportWidth: 1280, viewportHeight: 720};

    expect(() => parseSheet(`.a:hover { color: red }`, "a.css", {conv, variantPseudos})).toThrow("walker bug");
  });
});
