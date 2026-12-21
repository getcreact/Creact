import type {CrDomEventLike} from "../../src/web/types.js";

export type StubListener = (ev: CrDomEventLike) => void;

export function stubEvent(fields: Record<string, unknown>): CrDomEventLike {
  return fields as unknown as CrDomEventLike;
}

export class StubEventTarget {
  private listeners = new Map<string, StubListener[]>();

  addEventListener(type: string, cb: StubListener): void {
    const list = this.listeners.get(type) ?? [];
    list.push(cb);
    this.listeners.set(type, list);
  }

  removeEventListener(type: string, cb: StubListener): void {
    const list = this.listeners.get(type) ?? [];
    const idx = list.indexOf(cb);
    if (idx >= 0) list.splice(idx, 1);
  }

  count(type: string): number {
    return (this.listeners.get(type) ?? []).length;
  }

  fire(type: string, ev: Record<string, unknown>): void {
    const base = {
      type,
      target: this,
      currentTarget: this,
      preventDefault() {},
      stopPropagation() {},
      ...ev,
    };
    for (const cb of [...(this.listeners.get(type) ?? [])]) cb(stubEvent(base));
  }
}
