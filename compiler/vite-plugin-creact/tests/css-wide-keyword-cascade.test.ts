import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

describe("css-wide keywords in the cascade", () => {
  test("initial clears an earlier value", () => {
    expect(extract(`.a { width: 10px; } .a { width: initial; }`).styles.a).toEqual({width: null});
  });

  test("unset clears an earlier value", () => {
    expect(extract(`.a { opacity: 0.5; } .a { opacity: unset; }`).styles.a).toEqual({opacity: null});
  });

  test("inherit clears an earlier inherited value", () => {
    expect(extract(`.a { color: #ff0000; } .a { color: inherit; }`).styles.a).toEqual({color: null});
  });

  test("a keyword shorthand clears its longhands", () => {
    expect(extract(`.a { padding-top: 4px; } .a { padding: unset; }`).styles.a).toEqual({
      paddingTop: null,
      paddingRight: null,
      paddingBottom: null,
      paddingLeft: null,
      paddingX: null,
      paddingY: null,
    });
  });

  test("a keyword clears another class's value with null", () => {
    const {styles} = extract(`.red { color: #ff0000; } .kw { color: unset; }`);

    expect(styles.kw).toEqual({color: null, _rank: 2});
  });

  test("a keyword before the value it would clear still resets the UA default", () => {
    const {styles} = extract(`.kw { color: unset; } .red { color: #ff0000; }`);

    expect(styles.kw).toEqual({color: null, _rank: 1});
  });

  test("a keyword before the value it would clear is dropped when no UA rule sets the prop", () => {
    const {styles} = extract(`.kw { z-index: unset; } .top { z-index: 3; }`);

    expect(styles.kw).toEqual({});
  });
});

describe("css-wide keywords inside media queries and keyframes", () => {
  test("a keyword in @media emits only the UA resets", () => {
    const {mq} = extract(`@media (min-width: 5px) { .a { font-family: inherit; color: inherit; z-index: unset } }`);

    expect(mq["(min-width: 5px)"]?.a).toEqual({fontFamily: null, color: null});
  });

  test("a keyword in @keyframes emits nothing", () => {
    const {keyframes} = extract(`@keyframes k { from { color: inherit } to { color: #ff0000 } }`);

    expect(keyframes.k?.stops.map((stop) => stop.props)).toEqual([{}, {color: "#ff0000"}]);
  });
});

describe("revert-layer", () => {
  test("under cascade layers it warns that it resets instead of rolling back", () => {
    const {styles, warnings} = extract(`@layer base { .a { width: 1px; } } .a { width: revert-layer; }`);

    expect(styles.a).toEqual({});
    expect(warnings).toEqual([
      "[creact] test.css:1:41  .a { width: revert-layer }  approximated: width: revert-layer resets the property instead of rolling back to the previous cascade layer",
    ]);
  });

  test("without cascade layers it is revert and does not warn", () => {
    expect(extract(`.a { width: 1px; } .a { width: revert-layer; }`).warnings).toEqual([]);
  });
});
