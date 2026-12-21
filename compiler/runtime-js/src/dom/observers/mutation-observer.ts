import {warnOnce} from "../warn.js";

export class CrMutationObserver {
  constructor(readonly callback: (records: unknown[], observer: CrMutationObserver) => void) {}

  observe(_target: unknown, _options?: unknown): void {
    warnOnce("MutationObserver is not implemented on native: its callback never runs");
  }

  disconnect(): void {}

  takeRecords(): unknown[] {
    return [];
  }
}
