import {stackFrames} from "./error.js";
import formatLogArgs from "./format.js";
import {inspect} from "./inspect.js";
import formatTable from "./table.js";
import type {CrConsoleObject, CrEmit, CrInspectOptions, CrPrint} from "./types.js";

export default function reportMethods(emit: CrEmit, print: CrPrint): CrConsoleObject {
  return {
    trace: (...args: unknown[]): void => {
      const message = formatLogArgs(args);
      const frames = stackFrames(new Error().stack, 1);
      const header = message === "" ? "Trace" : `Trace: ${message}`;
      emit("error", frames.length === 0 ? header : `${header}\n${frames.join("\n")}`);
    },
    assert: (condition?: unknown, ...args: unknown[]): void => {
      if (condition) return;

      if (typeof args[0] === "string") args[0] = `Assertion failed: ${args[0]}`;
      else args.unshift("Assertion failed");
      print("error", args);
    },
    table: (data?: unknown, properties?: readonly string[]): void => {
      const text = formatTable(data, properties);
      if (text === undefined) print("log", [data]);
      else emit("log", text);
    },
    dir: (value?: unknown, options?: CrInspectOptions): void => {
      emit("log", inspect(value, {customInspect: false, ...options}));
    },
    dirxml: (...args: unknown[]): void => print("log", args),
  };
}
