import {describe, expect, test} from "bun:test";

import {compileDeclarations} from "./support/declaration-diagnostics";
import {declarationsStyle} from "./support/extract";
import {cssFamilyList, nativeFamilyList} from "./support/font-family-lists";

function emittedFamily(declaration: string): string {
  return String(declarationsStyle(declaration).fontFamily);
}

interface CrFamilyCase {
  readonly css: string;
  readonly emitted: string;
  readonly families: readonly string[];
}

const STACK_CASES: readonly CrFamilyCase[] = [
  {
    css: 'font-family: "Inter", "Helvetica Neue", sans-serif;',
    emitted: "Inter, Helvetica Neue, sans-serif",
    families: ["Inter", "Helvetica Neue", "sans-serif"],
  },
  {css: "font-family: Inter;", emitted: "Inter", families: ["Inter"]},
  {
    css: "font-family: monospace;",
    emitted: "monospace",
    families: ["monospace"],
  },
  {
    css: "font-family: 'Noto Sans JP', sans-serif;",
    emitted: "Noto Sans JP, sans-serif",
    families: ["Noto Sans JP", "sans-serif"],
  },
  {
    css: 'font-family: "Weird, Name", Arial;',
    emitted: '"Weird, Name", Arial',
    families: ["Weird, Name", "Arial"],
  },
  {
    css: 'font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;',
    emitted: "system-ui, -apple-system, Segoe UI, Roboto, sans-serif",
    families: ["system-ui", "-apple-system", "Segoe UI", "Roboto", "sans-serif"],
  },
  {
    css: 'font-family: -apple-system, BlinkMacSystemFont, "Fira Code", monospace;',
    emitted: "-apple-system, BlinkMacSystemFont, Fira Code, monospace",
    families: ["-apple-system", "BlinkMacSystemFont", "Fira Code", "monospace"],
  },
  {
    css: 'font-family: "1980 Display", serif;',
    emitted: '"1980 Display", serif',
    families: ["1980 Display", "serif"],
  },
  {
    css: 'font-family: "-1thing", serif;',
    emitted: '"-1thing", serif',
    families: ["-1thing", "serif"],
  },
  {
    css: 'font-family: "inherit", serif;',
    emitted: '"inherit", serif',
    families: ["inherit", "serif"],
  },
  {
    css: 'font-family: "initial", serif;',
    emitted: '"initial", serif',
    families: ["initial", "serif"],
  },
  {
    css: 'font-family: "unset", serif;',
    emitted: '"unset", serif',
    families: ["unset", "serif"],
  },
  {
    css: 'font-family: "revert", serif;',
    emitted: '"revert", serif',
    families: ["revert", "serif"],
  },
  {
    css: 'font-family: "revert-layer", serif;',
    emitted: '"revert-layer", serif',
    families: ["revert-layer", "serif"],
  },
  {
    css: 'font-family: "default", serif;',
    emitted: '"default", serif',
    families: ["default", "serif"],
  },
  {
    css: 'font-family: "Fira  Code", serif;',
    emitted: '"Fira  Code", serif',
    families: ["Fira  Code", "serif"],
  },
  {
    css: 'font-family: "\\30 abc", serif;',
    emitted: '"0abc", serif',
    families: ["0abc", "serif"],
  },
  {
    css: 'font-family: "メイリオ", serif;',
    emitted: '"メイリオ", serif',
    families: ["メイリオ", "serif"],
  },
  {
    css: 'font-family: "Ñoño Sans", serif;',
    emitted: '"Ñoño Sans", serif',
    families: ["Ñoño Sans", "serif"],
  },
  {
    css: 'font-family: "It\'s", serif;',
    emitted: '"It\'s", serif',
    families: ["It's", "serif"],
  },
  {
    css: 'font-family: "A\\"B", serif;',
    emitted: "'A\"B', serif",
    families: ['A"B', "serif"],
  },
  {
    css: 'font-family: "Segoe UI";',
    emitted: "Segoe UI",
    families: ["Segoe UI"],
  },
  {
    css: 'font-family: "A, B";',
    emitted: '"A, B"',
    families: ["A, B"],
  },
];

describe("font-family stacks", () => {
  test.each([...STACK_CASES])("$css emits $emitted", ({css, emitted}) => {
    expect(declarationsStyle(css).fontFamily).toBe(emitted);
  });

  test.each([...STACK_CASES])("native re-splits $css back into its families", ({css, families}) => {
    expect(nativeFamilyList(emittedFamily(css))).toEqual([...families]);
  });

  test.each([...STACK_CASES])("css re-parses $css back into its families", ({css, families}) => {
    expect(cssFamilyList(emittedFamily(css))).toEqual([...families]);
  });
});

describe("font-family quoting", () => {
  test("keeps the declared fallback order", () => {
    expect(declarationsStyle("font-family: A, B, C, sans-serif;").fontFamily).toBe("A, B, C, sans-serif");
  });

  test.each(["serif", "sans-serif", "monospace", "cursive", "fantasy", "system-ui", "ui-monospace"])("keeps a trailing %s unquoted", (generic) => {
    expect(declarationsStyle(`font-family: Inter, ${generic};`).fontFamily).toBe(`Inter, ${generic}`);
  });

  test("leaves an unquoted multi-word family bare", () => {
    expect(declarationsStyle("font-family: Helvetica Neue, serif;").fontFamily).toBe("Helvetica Neue, serif");
  });

  test.each(["INHERIT", "Default"])("quotes the css-wide keyword %s whatever its case", (reserved) => {
    expect(declarationsStyle(`font-family: "${reserved}", serif;`).fontFamily).toBe(`"${reserved}", serif`);
  });
});

describe("families no quoting could carry", () => {
  test.each([
    ['font-family: "back\\\\slash name", serif;', "back\\slash name", {fontFamily: "serif"}],
    ['font-family: "quote\\" and apos\' both", serif;', "quote\" and apos' both", {fontFamily: "serif"}],
    ['font-family: " Inter ", serif;', " Inter ", {fontFamily: "serif"}],
    ['font-family: "trailing tab\\9 ", serif;', "trailing tab\t", {fontFamily: "serif"}],
    ['font-family: "two\\A lines", serif;', "two\nlines", {fontFamily: "serif"}],
    ['font-family: "back\\\\slash name";', "back\\slash name", {}],
  ])("%s drops %p", (css, dropped, style) => {
    expect(compileDeclarations(css)).toEqual({
      style,
      diagnostics: [`dropped: font-family: ${JSON.stringify(dropped)} [unsupported-value]`],
    });
  });
});
