import type {CrInputListener, CrInputShim} from "../types/shims.js";

export class CrTestInput implements CrInputShim {
  private listener: CrInputListener | null = null;

  subscribe = (listener: CrInputListener): number => {
    this.listener = listener;

    return 1;
  };

  unsubscribe = (): void => {
    this.listener = null;
  };

  send(handle: number, event: Record<string, unknown>): void {
    if (!this.listener) throw new Error("CrTestInput: no root is listening for input; create the root after installTestHost()");

    this.listener(handle, JSON.stringify(event));
  }
}
