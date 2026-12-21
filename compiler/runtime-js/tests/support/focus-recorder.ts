import {beforeEach} from "bun:test";

import {hostGlobals} from "./globals.js";

export function recordFocusPerTest(native: Readonly<Record<string, unknown>> = {}): readonly number[] {
  const focused: number[] = [];
  beforeEach(() => {
    focused.length = 0;
    hostGlobals.__cr_native = {...native, setFocus: (handle: number) => void focused.push(handle)};
  });

  return focused;
}
