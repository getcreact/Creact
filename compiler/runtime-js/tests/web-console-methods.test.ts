import {describe, expect, test} from "bun:test";

import installConsole from "../src/globals/console.js";
import {type ConsoleCall, consoleMethod, loggedText, recordingConsole} from "./support/console-recorder.js";

function installedConsole() {
  const recorded = recordingConsole();
  installConsole(recorded.host);

  return recorded;
}

describe("console.time", () => {
  test("starting a running label warns", () => {
    const {host, calls} = installedConsole();
    consoleMethod(host, "time")("t");

    consoleMethod(host, "time")("t");

    expect(calls).toEqual([["warn", ["Label 't' already exists for console.time()"]]]);
  });

  test("timeLog prints milliseconds and the extra arguments", () => {
    const {host, calls, clock} = installedConsole();
    consoleMethod(host, "time")("t");
    clock.t = 1.2345;

    consoleMethod(host, "timeLog")("t", "extra", {a: 1});

    expect(loggedText(calls, 0)).toMatch(/^t: 1\.23\d?ms extra \{ a: 1 \}$/);
  });

  test("timeEnd prints seconds past one second", () => {
    const {host, calls, clock} = installedConsole();
    consoleMethod(host, "time")("t");
    clock.t = 1500;

    consoleMethod(host, "timeEnd")("t");

    expect(calls).toEqual([["log", ["t: 1.500s"]]]);
  });

  test("timeEnd prints m:ss.mmm past one minute", () => {
    const {host, calls, clock} = installedConsole();
    consoleMethod(host, "time")();
    clock.t = 62345;

    consoleMethod(host, "timeEnd")();

    expect(calls).toEqual([["log", ["default: 1:02.345 (m:ss.mmm)"]]]);
  });

  test("timeEnd stops the label", () => {
    const {host, calls} = installedConsole();
    consoleMethod(host, "time")("t");
    consoleMethod(host, "timeEnd")("t");

    consoleMethod(host, "timeEnd")("t");

    expect(calls.at(-1)).toEqual(["warn", ["No such label 't' for console.timeEnd()"]]);
  });

  test("timeLog warns for an unknown label", () => {
    const {host, calls} = installedConsole();

    consoleMethod(host, "timeLog")("gone");

    expect(calls).toEqual([["warn", ["No such label 'gone' for console.timeLog()"]]]);
  });

  test("falls back to Date.now without performance", () => {
    const calls: ConsoleCall[] = [];
    const host = {console: {log: (...args: unknown[]) => calls.push(["log", args])}};
    installConsole(host);

    consoleMethod(host, "time")();
    consoleMethod(host, "timeEnd")();

    expect(loggedText(calls, 0)).toMatch(/^default: \d+(\.\d+)?ms$/);
  });
});

describe("console.trace", () => {
  test("prints the formatted message then stack frames as an error", () => {
    const {host, calls} = installedConsole();

    consoleMethod(host, "trace")("hi %s", "there");

    const [title, ...frames] = loggedText(calls, 0).split("\n");
    expect(calls[0]?.[0]).toBe("error");
    expect(title).toBe("Trace: hi there");
    expect(frames.length).toBeGreaterThan(0);
    for (const frame of frames) expect(frame).toMatch(/^\s*at /);
  });

  test("without a message the title is Trace", () => {
    const {host, calls} = installedConsole();

    consoleMethod(host, "trace")();

    expect(loggedText(calls, 0).split("\n")[0]).toBe("Trace");
  });
});

describe("console.table", () => {
  test("draws objects as a box and summarizes nested values", () => {
    const {host, calls} = installedConsole();

    consoleMethod(
      host,
      "table",
    )([
      {a: 1, b: {x: 1, y: 2, z: 3}},
      {a: [1, 2, 3, 4, 5], c: "s"},
    ]);

    expect(calls).toEqual([
      [
        "log",
        [
          "┌─────────┬───────────────────────────────┬──────────┬─────┐\n│ (index) │ a                             │ b        │ c   │\n├─────────┼───────────────────────────────┼──────────┼─────┤\n│ 0       │ 1                             │ [Object] │     │\n│ 1       │ [ 1, 2, 3, ... 2 more items ] │          │ 's' │\n└─────────┴───────────────────────────────┴──────────┴─────┘",
        ],
      ],
    ]);
  });

  test.each([
    ["chosen columns", [{r1: {c: 1}, r2: {c: 2}}, ["c"]], "┌─────────┬───┐\n│ (index) │ c │\n├─────────┼───┤\n│ r1      │ 1 │\n│ r2      │ 2 │\n└─────────┴───┘"],
    [
      "primitive rows",
      [[1, {a: 1}]],
      "┌─────────┬───┬────────┐\n│ (index) │ a │ Values │\n├─────────┼───┼────────┤\n│ 0       │   │ 1      │\n│ 1       │ 1 │        │\n└─────────┴───┴────────┘",
    ],
    [
      "a Map",
      [new Map([["k", 1]])],
      "┌───────────────────┬─────┬────────┐\n│ (iteration index) │ Key │ Values │\n├───────────────────┼─────┼────────┤\n│ 0                 │ 'k' │ 1      │\n└───────────────────┴─────┴────────┘",
    ],
    [
      "a Set",
      [new Set(["x"])],
      "┌───────────────────┬────────┐\n│ (iteration index) │ Values │\n├───────────────────┼────────┤\n│ 0                 │ 'x'    │\n└───────────────────┴────────┘",
    ],
    ["a primitive", [5], "5"],
  ])("draws %s", (_label, args, expected) => {
    const {host, calls} = installedConsole();

    consoleMethod(host, "table")(...args);

    expect(calls).toEqual([["log", [expected]]]);
  });

  test("is indented inside a group", () => {
    const {host, calls} = installedConsole();
    consoleMethod(host, "group")();

    consoleMethod(host, "table")([1]);

    const lines = loggedText(calls, 0).split("\n");
    expect(lines).toHaveLength(5);
    for (const line of lines) expect(line.startsWith("  ")).toBe(true);
  });
});

describe("console.dir", () => {
  test("uses the inspect options", () => {
    const {host, calls} = installedConsole();

    consoleMethod(host, "dir")({a: {b: {c: {d: 1}}}}, {depth: 0});

    expect(calls).toEqual([["log", ["{ a: [Object] }"]]]);
  });

  test("skips custom inspect", () => {
    const {host, calls} = installedConsole();

    consoleMethod(host, "dir")({x: {[Symbol.for("nodejs.util.inspect.custom")]: () => "C"}});

    expect(calls).toEqual([["log", ["{\n  x: {\n    [Symbol(nodejs.util.inspect.custom)]: [Function: [nodejs.util.inspect.custom]]\n  }\n}"]]]);
  });

  test("dirxml formats like log", () => {
    const {host, calls} = installedConsole();

    consoleMethod(host, "dirxml")("%s!", "x");

    expect(calls).toEqual([["log", ["x!"]]]);
  });
});
