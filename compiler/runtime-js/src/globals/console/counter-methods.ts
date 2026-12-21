import type {CrConsoleObject, CrConsoleState, CrEmit} from "./types.js";

export default function counterMethods(state: CrConsoleState, emit: CrEmit): CrConsoleObject {
  return {
    count: (label: unknown = "default"): void => {
      const key = `${label}`;
      const count = (state.counts.get(key) ?? 0) + 1;
      state.counts.set(key, count);
      emit("log", `${key}: ${count}`);
    },
    countReset: (label: unknown = "default"): void => {
      const key = `${label}`;
      if (state.counts.has(key)) state.counts.set(key, 0);
      else emit("warn", `Count for '${key}' does not exist`);
    },
  };
}
