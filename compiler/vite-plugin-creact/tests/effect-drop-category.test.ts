import {describe, expect, test} from "bun:test";

import {extract, summaryOf} from "./support/extract";

const DROPPED_EFFECTS: readonly (readonly [string, string, string, string])[] = [
  ["filter: url(#a)", "filter: url() filters are not supported", "filter", "filters"],
  ["filter: banana(3)", "filter: banana(3)", "filter", "filters"],
  ["backdrop-filter: url(#a)", "backdrop-filter: url() filters are not supported", "filter", "filters"],
  ["backdrop-filter: banana(3)", "backdrop-filter: banana(3)", "filter", "filters"],
  ["box-shadow: 0 0 4px", "box-shadow: shadow color: currentColor is not supported", "shadow", "shadows"],
  ["box-shadow: banana", "box-shadow: banana", "shadow", "shadows"],
  ["transform: banana(1)", "transform: banana(1)", "transform", "transforms"],
  ["background-image: url(a.png)", "background-image: url() images are not supported", "gradient", "gradients"],
];

describe("effect drops report the category of their property", () => {
  test.each(DROPPED_EFFECTS)("%s is dropped with its reason and category", (declaration, reason, category) => {
    const {styles, warnings} = extract(`.x{${declaration}}`);

    expect(styles.x).toEqual({});
    expect(warnings).toEqual([`[creact] test.css:1:4  .x { ${declaration} }  dropped: ${reason} [${category}]`]);
  });

  test.each(DROPPED_EFFECTS)("%s is counted under its category in the summary", (declaration, _reason, _category, label) => {
    expect(summaryOf(`.x{${declaration}}`)).toBe(`dropped 1 unsupported features (1 ${label})`);
  });
});
