import {afterEach, describe, expect, test} from "bun:test";

import {buildPropsForHost, resolveStyle} from "../src/reconciler/style/element-style.js";
import {resetStyleGlobals, setStyleGlobals} from "./support/style-globals.js";

function loadTables(styles: object, mq: object = {}): void {
  setStyleGlobals({styles, mq, viewport: {width: 800, height: 600}});
}

afterEach(resetStyleGlobals);

describe("ranked style tables", () => {
  test.each(["late early", "early late"])("the higher rank wins in the className order %s", (className) => {
    loadTables({
      early: {color: "#00ff00", _rank: {color: 1}},
      late: {color: "#ff0000", _rank: {color: 2}},
    });

    expect(resolveStyle(className).color).toBe("#ff0000");
  });

  test("a numeric rank applies to every prop of the entry", () => {
    loadTables({
      early: {color: "#00ff00", width: 1, _rank: 1},
      late: {color: "#ff0000", width: 2, _rank: 2},
    });

    expect(resolveStyle("late early")).toEqual({color: "#ff0000", width: 2});
  });

  test("unranked props keep className order", () => {
    loadTables({a: {color: "#00ff00"}, b: {color: "#ff0000"}});

    expect(resolveStyle("b a").color).toBe("#00ff00");
  });

  test.each(["reset red", "red reset"])("a higher-ranked null removes the value in the className order %s", (className) => {
    loadTables({
      red: {backgroundColor: "#ff0000", _rank: {backgroundColor: 1}},
      reset: {backgroundColor: null, _rank: {backgroundColor: 2}},
    });

    expect(resolveStyle(className)).toEqual({});
  });

  test("a shorthand drops the lower-ranked longhands merged before it", () => {
    loadTables({
      side: {paddingLeft: 24, _rank: 1},
      all: {paddingX: 4, paddingY: 4, _rank: 2},
    });

    expect(resolveStyle("side all")).toEqual({paddingX: 4, paddingY: 4});
  });

  test("a longhand of the same rank as its shorthand stays", () => {
    loadTables({card: {paddingX: 4, paddingLeft: 24, _rank: 1}});

    expect(resolveStyle("card")).toEqual({paddingX: 4, paddingLeft: 24});
  });

  test("a variant entry competes by rank", () => {
    loadTables({
      a: {},
      "a:hover": {color: "#00ff00", _rank: {color: 2}},
      b: {color: "#ff0000", _rank: {color: 1}},
    });

    expect(resolveStyle("a b", "hover").color).toBe("#00ff00");
  });

  test("a media entry competes by rank", () => {
    loadTables({b: {color: "#00ff00", _rank: {color: 2}}}, {"(min-width: 100px)": {a: {color: "#ff0000", _rank: {color: 1}}}});

    expect(resolveStyle("b a").color).toBe("#00ff00");
  });

  test("metadata keys never reach the resolved style", () => {
    loadTables({a: {color: "#ff0000", _rank: {color: 1}, _important: ["color"]}});

    expect(resolveStyle("a")).toEqual({color: "#ff0000"});
  });
});

describe("important class props and inline style", () => {
  test("an important prop beats inline style", () => {
    loadTables({a: {color: "#00ff00", _important: ["color"]}});

    expect(buildPropsForHost({className: "a", style: {color: "#ff0000"}}).color).toBe("#00ff00");
  });

  test("inline style beats a normal prop next to an important one", () => {
    loadTables({a: {color: "#ff0000", width: 4, _important: ["width"]}});

    expect(buildPropsForHost({className: "a", style: {color: "#00ff00", width: 9}})).toEqual({color: "#00ff00", width: 4});
  });

  test("an important null removes the inline value", () => {
    loadTables({a: {color: null, _important: ["color"]}});

    expect(buildPropsForHost({className: "a", style: {color: "#ff0000"}})).toEqual({});
  });
});
