import type {CrAbortSignal} from "../../src/globals/abort-signal.js";

export function abortOf(signal: CrAbortSignal): Promise<void> {
  return new Promise((resolve) => signal.addEventListener("abort", () => resolve()));
}
