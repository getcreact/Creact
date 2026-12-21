import formatElapsedTime from "./elapsed-time.js";
import type {CrConsoleObject, CrConsoleState, CrEmit, CrPrint} from "./types.js";

export default function timerMethods(now: () => number, state: CrConsoleState, emit: CrEmit, print: CrPrint): CrConsoleObject {
  const elapsed = (method: string, key: string): string | undefined => {
    const start = state.timers.get(key);
    if (start === undefined) {
      emit("warn", `No such label '${key}' for console.${method}()`);

      return undefined;
    }

    return formatElapsedTime(now() - start);
  };

  return {
    time: (label: unknown = "default"): void => {
      const key = `${label}`;
      if (state.timers.has(key)) emit("warn", `Label '${key}' already exists for console.time()`);
      else state.timers.set(key, now());
    },
    timeLog: (label: unknown = "default", ...data: unknown[]): void => {
      const key = `${label}`;
      const time = elapsed("timeLog", key);
      if (time !== undefined) print("log", ["%s: %s", key, time, ...data]);
    },
    timeEnd: (label: unknown = "default"): void => {
      const key = `${label}`;
      const time = elapsed("timeEnd", key);
      if (time === undefined) return;

      state.timers.delete(key);
      print("log", ["%s: %s", key, time]);
    },
  };
}
