import type {CrConsoleObject, CrConsoleState, CrPrint} from "./types.js";

export default function groupMethods(state: CrConsoleState, print: CrPrint): CrConsoleObject {
  const group = (...label: unknown[]): void => {
    if (label.length > 0) print("log", label);
    state.indent += "  ";
  };

  return {
    group,
    groupCollapsed: group,
    groupEnd: (): void => {
      state.indent = state.indent.slice(0, -2);
    },
  };
}
