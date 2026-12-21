import {act} from "react";

type Listener = (handle: number, json: string) => number | boolean | undefined;

export class MultiInput {
  private subs = new Map<number, Listener>();

  private next = 1;

  subscribe = (cb: Listener): number => {
    this.subs.set(this.next, cb);

    return this.next++;
  };

  unsubscribe = (token: number): void => {
    this.subs.delete(token);
  };

  get count(): number {
    return this.subs.size;
  }

  send(handle: number, event: Record<string, unknown>): number {
    return this.bubble([handle], event);
  }

  bubble(handles: number[], event: Record<string, unknown>): number {
    const json = JSON.stringify(event);
    let bits = 0;
    act(() => {
      for (const h of handles) {
        for (const cb of [...this.subs.values()]) bits |= Number(cb(h, json) ?? 0);
        if (bits & 1) break;
      }
    });

    return bits;
  }
}
