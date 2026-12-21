import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

describe("ancestor selectors: table entries", () => {
  test("a descendant selector is keyed on the target with an ancestor condition", () => {
    const {styles} = extract(`.p .c { width: 1px; }`);

    expect(styles).toEqual({".p .c": {width: 1, _target: "c", _when: {up: [{classes: ["p"]}]}}});
  });

  test("a child combinator marks the step as a direct parent", () => {
    const {styles} = extract(`.p > .c { width: 1px; }`);

    expect(styles[".p > .c"]?._when).toEqual({up: [{classes: ["p"], child: true}]});
  });

  test("an ancestor can require a pseudo-class state", () => {
    const {styles} = extract(`.p:hover .c { width: 1px; }`);

    expect(styles[".p:hover .c"]?._when).toEqual({up: [{classes: ["p"], state: "hover"}]});
  });

  test("steps are listed nearest ancestor first and the target keeps its variant", () => {
    const {styles} = extract(`.a > .b .c:focus { width: 1px; }`);

    expect(styles[".a > .b .c:focus"]).toEqual({
      width: 1,
      _target: "c:focus",
      _when: {up: [{classes: ["b"]}, {classes: ["a"], child: true}]},
    });
  });

  test("a compound selector requires the extra classes on the same element", () => {
    const {styles} = extract(`.x.y { width: 1px; }`);

    expect(styles[".x.y"]).toEqual({width: 1, _target: "x", _when: {self: ["y"]}});
  });

  test("an ancestor compound needs all of its classes", () => {
    const {styles} = extract(`.a.b .c { width: 1px; }`);

    expect(styles[".a.b .c"]?._when).toEqual({up: [{classes: ["a", "b"]}]});
  });

  test("a universal step matches any element between", () => {
    const {styles} = extract(`.a > * > .c { width: 1px; }`);

    expect(styles[".a > * > .c"]?._when).toEqual({
      up: [
        {classes: [], child: true},
        {classes: ["a"], child: true},
      ],
    });
  });

  test(":is() around a descendant selector is unwrapped", () => {
    const {styles} = extract(`:is(.dark .x) { width: 1px; }`);

    expect(styles).toEqual({".dark .x": {width: 1, _target: "x", _when: {up: [{classes: ["dark"]}]}}});
  });

  test(":where() alternatives become one entry each", () => {
    const {styles} = extract(`.x:where(.dark, .dark *) { width: 1px; }`);

    expect(styles).toEqual({
      ".x.dark": {width: 1, _target: "x", _when: {self: ["dark"]}},
      ".dark .x": {width: 1, _target: "x", _when: {up: [{classes: ["dark"]}]}},
    });
  });

  test("a class name with selector characters is escaped in the key only", () => {
    const {styles} = extract(`.group:hover .group-hover\\:w-1 { width: 1px; }`);

    expect(styles[".group:hover .group-hover\\:w-1"]).toEqual({
      width: 1,
      _target: "group-hover:w-1",
      _when: {up: [{classes: ["group"], state: "hover"}]},
    });
  });

  test("the tailwind v4 group-hover shape nests :is(:where(.group):hover *)", () => {
    const {styles} = extract(String.raw`.group-hover\:w-1 { &:is(:where(.group):hover *) { width: 1px; } }`);

    expect(styles).toEqual({
      ".group:hover .group-hover\\:w-1": {
        width: 1,
        _target: "group-hover:w-1",
        _when: {up: [{classes: ["group"], state: "hover"}]},
      },
    });
  });

  test("an ancestor rule inside @media lands in that query's table", () => {
    const {styles, mq} = extract(`@media (min-width: 10px) { .p .c { width: 1px; } }`);

    expect(styles).toEqual({});
    expect(mq["(min-width: 10px)"]).toEqual({".p .c": {width: 1, _target: "c", _when: {up: [{classes: ["p"]}]}}});
  });

  test("custom properties declared under an ancestor selector stay on the entry", () => {
    const {styles} = extract(`.dark .card { --bg: #000000; } .card { color: var(--bg); }`);

    expect(styles).toEqual({
      ".dark .card": {"--bg": "#000000", _target: "card", _when: {up: [{classes: ["dark"]}]}},
      card: {color: "var(--bg)"},
    });
  });
});

describe("ancestor selectors: specificity", () => {
  test("a descendant rule outranks the plain class rule", () => {
    const {styles} = extract(`.p .c { width: 2px; } .c { width: 1px; }`);

    expect(styles).toEqual({
      ".p .c": {width: 2, _rank: 2, _target: "c", _when: {up: [{classes: ["p"]}]}},
      c: {width: 1, _rank: 1},
    });
  });

  test("a more specific later rule still loses to !important", () => {
    const {styles} = extract(`.c { width: 1px !important; } .p .c { width: 2px; }`);

    expect(styles.c).toEqual({width: 1, _important: ["width"]});
    expect(styles[".p .c"]).not.toHaveProperty("width");
  });

  test(":where() adds no specificity", () => {
    const {styles} = extract(`.x:where(.dark *) { width: 1px; } .x { width: 2px; }`);

    expect(styles.x).toEqual({width: 2});
    expect(styles[".dark .x"]).not.toHaveProperty("width");
  });

  test(":is() adds its argument's specificity", () => {
    const {styles} = extract(`:is(.p .y) { width: 1px; } .y { width: 2px; }`);

    expect(styles).toEqual({
      ".p .y": {width: 1, _rank: 2, _target: "y", _when: {up: [{classes: ["p"]}]}},
      y: {width: 2, _rank: 1},
    });
  });
});
