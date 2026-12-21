import {describe, expect, test} from "bun:test";

import {installPerformance} from "../src/globals/performance.js";
import {CrPerformanceEntry, CrPerformanceMark, CrPerformanceMeasure} from "../src/globals/performance/entries.js";
import {installClockedPerformance, type InstalledPerformance} from "./support/performance-clock.js";

describe("installPerformance", () => {
  test("keeps the host now()", () => {
    const {perf} = installClockedPerformance();

    expect(perf.now()).toBe(100);
  });

  test("adds timeOrigin as Date.now() minus now()", () => {
    const before = Date.now();
    const {perf} = installClockedPerformance();

    expect(perf.timeOrigin).toBeGreaterThanOrEqual(before - 100 - 1);
    expect(perf.timeOrigin).toBeLessThanOrEqual(Date.now() - 100 + 1);
  });

  test("toJSON reports the timeOrigin", () => {
    const {perf} = installClockedPerformance();

    expect(perf.toJSON()).toEqual({timeOrigin: perf.timeOrigin});
  });

  test("creates a ticking performance when missing", () => {
    const scope: Record<string, unknown> = {};

    installPerformance(scope);

    const perf = scope.performance as InstalledPerformance;
    expect(perf.now()).toBeGreaterThanOrEqual(0);
    expect(perf.timeOrigin).toBeGreaterThan(0);
  });

  test("keeps existing members and fills in the missing ones", () => {
    const mark = (): string => "native";
    const scope: Record<string, unknown> = {performance: {now: () => 1, mark, timeOrigin: 5}};

    installPerformance(scope);

    const perf = scope.performance as Record<string, unknown>;
    expect([perf.mark, perf.timeOrigin]).toEqual([mark, 5]);
    expect(perf.measure).toBeInstanceOf(Function);
  });

  test("installs the entry classes when missing", () => {
    const {scope} = installClockedPerformance();

    expect([scope.PerformanceEntry, scope.PerformanceMark, scope.PerformanceMeasure]).toEqual([CrPerformanceEntry, CrPerformanceMark, CrPerformanceMeasure]);
  });
});

describe("PerformanceMark constructor", () => {
  test("builds an entry from a name and options", () => {
    const mark = new CrPerformanceMark("free", {startTime: 3, detail: "d"});

    expect([mark.name, mark.startTime, mark.detail, mark.entryType]).toEqual(["free", 3, "d", "mark"]);
  });

  test("a constructed mark is not buffered", () => {
    const {perf} = installClockedPerformance();

    new CrPerformanceMark("free");

    expect(perf.getEntries()).toEqual([]);
  });

  test("throws TypeError without a name", () => {
    expect(() => new (CrPerformanceMark as unknown as new () => unknown)()).toThrow(TypeError);
  });
});

describe("performance.measure options", () => {
  test("options with only detail still forbid an end mark", () => {
    const {perf} = installClockedPerformance();
    perf.mark("m");

    expect(() => perf.measure("x", {detail: 1}, "m")).toThrow(TypeError);
  });
});
