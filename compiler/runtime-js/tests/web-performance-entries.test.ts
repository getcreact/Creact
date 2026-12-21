import {describe, expect, test} from "bun:test";

import {CrDOMException} from "../src/globals/dom-exception.js";
import {CrPerformanceMark, CrPerformanceMeasure} from "../src/globals/performance/entries.js";
import {entryNames, installClockedPerformance} from "./support/performance-clock.js";
import {thrown} from "./support/thrown.js";

describe("mark", () => {
  test("records a mark entry at now()", () => {
    const {perf} = installClockedPerformance();

    const mark = perf.mark("start");

    expect(mark).toBeInstanceOf(CrPerformanceMark);
    expect([mark.name, mark.entryType, mark.startTime, mark.duration]).toEqual(["start", "mark", 100, 0]);
  });

  test("detail is a structured clone", () => {
    const {perf} = installClockedPerformance();
    const detail = {a: [1]};

    const mark = perf.mark("start", {detail});

    expect(mark.detail).toEqual(detail);
    expect(mark.detail).not.toBe(detail);
  });

  test("detail defaults to null", () => {
    const {perf} = installClockedPerformance();

    expect(perf.mark("plain").detail).toBeNull();
  });

  test("toJSON lists the entry fields", () => {
    const {perf} = installClockedPerformance();

    expect(perf.mark("start", {detail: {a: [1]}}).toJSON()).toEqual({name: "start", entryType: "mark", startTime: 100, duration: 0, detail: {a: [1]}});
  });

  test("takes an explicit startTime", () => {
    const {perf} = installClockedPerformance();

    expect(perf.mark("x", {startTime: 5}).startTime).toBe(5);
  });

  test("a negative startTime throws TypeError", () => {
    const {perf} = installClockedPerformance();

    expect(() => perf.mark("x", {startTime: -1})).toThrow(TypeError);
  });

  test("an uncloneable detail throws DataCloneError", () => {
    const {perf} = installClockedPerformance();

    const error = thrown(() => perf.mark("x", {detail: () => 1}));

    expect(error).toBeInstanceOf(CrDOMException);
    expect(error.name).toBe("DataCloneError");
  });
});

describe("measure", () => {
  test("spans two marks", () => {
    const {perf, clock} = installClockedPerformance();
    perf.mark("a");
    clock.t = 150;
    perf.mark("b");
    clock.t = 400;

    const measure = perf.measure("a-b", "a", "b");

    expect(measure).toBeInstanceOf(CrPerformanceMeasure);
    expect([measure.name, measure.entryType, measure.startTime, measure.duration, measure.detail]).toEqual(["a-b", "measure", 100, 50, null]);
  });

  test("without marks it spans from 0 to now", () => {
    const {perf, clock} = installClockedPerformance();
    clock.t = 300;

    const measure = perf.measure("all");

    expect([measure.startTime, measure.duration]).toEqual([0, 300]);
  });

  test("with only a start mark it spans from that mark to now", () => {
    const {perf, clock} = installClockedPerformance();
    clock.t = 300;
    perf.mark("m", {startTime: 120});

    expect(perf.measure("since", "m").duration).toBe(180);
  });

  test("uses the latest mark with a name", () => {
    const {perf} = installClockedPerformance();
    perf.mark("m", {startTime: 10});
    perf.mark("m", {startTime: 20});

    expect(perf.measure("x", "m").startTime).toBe(20);
  });

  test.each([
    ["start mark and end number with detail", {start: "s", end: 500, detail: {k: 1}}, [200, 300, {k: 1}]],
    ["start and duration", {start: 100, duration: 50}, [100, 50, null]],
    ["end and duration", {end: 900, duration: 100}, [800, 100, null]],
    ["start only", {start: 300}, [300, 700, null]],
    ["no fields", {}, [0, 1000, null]],
  ])("options with %s", (_label, options, expected) => {
    const {perf, clock} = installClockedPerformance();
    clock.t = 1000;
    perf.mark("s", {startTime: 200});

    const measure = perf.measure("m", options);

    expect([measure.startTime, measure.duration, measure.detail]).toEqual(expected);
  });

  test.each([
    ["start, end and duration together", {start: 1, end: 2, duration: 1}, undefined],
    ["only a duration", {duration: 1}, undefined],
    ["options plus an end mark", {start: 1}, "m"],
    ["a negative start", {start: -5}, undefined],
  ])("throws TypeError for %s", (_label, options, endMark) => {
    const {perf} = installClockedPerformance();
    perf.mark("m");

    expect(() => perf.measure("x", options, endMark)).toThrow(TypeError);
  });

  test("an unknown mark throws a SyntaxError DOMException", () => {
    const {perf} = installClockedPerformance();

    const error = thrown(() => perf.measure("x", "nope"));

    expect(error).toBeInstanceOf(CrDOMException);
    expect(error.name).toBe("SyntaxError");
  });
});

describe("entry buffer", () => {
  function bufferedPerformance() {
    const {perf} = installClockedPerformance();
    perf.mark("late", {startTime: 50});
    perf.mark("early", {startTime: 10});
    perf.measure("m", {start: 20, end: 30});

    return perf;
  }

  test("getEntries is sorted by startTime", () => {
    expect(entryNames(bufferedPerformance().getEntries())).toEqual(["early", "m", "late"]);
  });

  test("getEntriesByType filters by entry type", () => {
    const perf = bufferedPerformance();

    expect(entryNames(perf.getEntriesByType("mark"))).toEqual(["early", "late"]);
    expect(entryNames(perf.getEntriesByType("measure"))).toEqual(["m"]);
    expect(perf.getEntriesByType("navigation")).toEqual([]);
  });

  test("getEntriesByName filters by name and optional type", () => {
    const perf = bufferedPerformance();

    expect(entryNames(perf.getEntriesByName("m"))).toEqual(["m"]);
    expect(perf.getEntriesByName("m", "mark")).toEqual([]);
  });

  test("returned arrays are copies", () => {
    const {perf} = installClockedPerformance();
    perf.mark("a");

    perf.getEntries().length = 0;

    expect(perf.getEntries()).toHaveLength(1);
  });

  test("clearMarks with a name removes only that mark", () => {
    const {perf} = installClockedPerformance();
    perf.mark("a");
    perf.mark("b");
    perf.measure("m1");

    perf.clearMarks("a");

    expect(entryNames(perf.getEntries())).toEqual(["m1", "b"]);
  });

  test("clearMeasures without a name removes every measure", () => {
    const {perf} = installClockedPerformance();
    perf.mark("a");
    perf.measure("m1");
    perf.measure("m2");

    perf.clearMeasures();

    expect(entryNames(perf.getEntries())).toEqual(["a"]);
  });

  test("clearMarks without a name removes every mark", () => {
    const {perf} = installClockedPerformance();
    perf.mark("a");
    perf.mark("b");

    perf.clearMarks();

    expect(perf.getEntries()).toEqual([]);
  });
});
