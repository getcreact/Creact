import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

describe("system values in extracted styles", () => {
  test("env(safe-area-inset-*) and AccentColor compile to reserved runtime variables", () => {
    const {styles} = extract(`.a { padding-top: env(safe-area-inset-top, 4px); color: AccentColor; }`);

    expect(styles.a).toEqual({
      paddingTop: "var(--creact-env-safe-area-inset-top, 4px)",
      color: "var(--creact-sys-accentcolor)",
    });
  });

  test("class names and strings that mention them are left alone", () => {
    const {styles, warnings} = extract(`.AccentColor { content: "AccentColor"; width: 1px; }`);

    expect(styles).toEqual({AccentColor: {width: 1}});
    expect(warnings).toEqual(['[creact] test.css:1:16  .AccentColor { content: "AccentColor" }  dropped: content is not supported [unsupported-prop]']);
  });
});
