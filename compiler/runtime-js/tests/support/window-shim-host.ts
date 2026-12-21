import {installEventListenerShim} from "../../src/globals/event-listeners.js";
import type {CrMutableGlobal} from "../../src/globals/types.js";

type CrHostCallback = (handle: number, json: string) => number | undefined;

export interface CrShimEvent {
  type: string;
  key: string;
  code: string;
  shiftKey: boolean;
  ctrlKey: boolean;
  altKey: boolean;
  metaKey: boolean;
  preventDefault(): void;
  stopPropagation(): void;
  stopImmediatePropagation(): void;
  getModifierState(key: string): boolean;
}

export type CrShimListener = ((event: CrShimEvent) => void) | {handleEvent(event: CrShimEvent): void};

export interface CrShimTarget {
  addEventListener(type: string, listener: CrShimListener, options?: boolean | {once?: boolean; signal?: AbortSignal}): void;
  removeEventListener(type: string, listener: CrShimListener, options?: boolean): void;
  dispatchEvent(event: {type: string}): boolean;
}

const SILENT_CONSOLE = {log: () => {}, warn: () => {}, error: () => {}, debug: () => {}, info: () => {}};

export class FakeKeyHost {
  readonly g: CrMutableGlobal;

  activeSubscriptions = 0;

  private callback: CrHostCallback | null = null;

  constructor() {
    this.g = {
      window: {},
      console: SILENT_CONSOLE,
      __cr_input: {
        subscribe: (callback: CrHostCallback) => {
          this.callback = callback;
          this.activeSubscriptions++;

          return 1;
        },
        unsubscribe: () => {
          this.callback = null;
          this.activeSubscriptions--;
        },
      },
    };
  }

  get window(): CrShimTarget {
    return this.g.window as unknown as CrShimTarget;
  }

  get document(): {readonly hidden: boolean} {
    return this.g.document as {readonly hidden: boolean};
  }

  fire(type: "keyDown" | "keyUp", payload: Record<string, unknown>): number | undefined {
    return this.callback?.(0, JSON.stringify({type, ...payload}));
  }

  fireVisibility(hidden: boolean): void {
    this.callback?.(0, JSON.stringify({type: "visibilitychange", window: true, hidden}));
  }
}

export function shimmedKeyHost(): FakeKeyHost {
  const host = new FakeKeyHost();
  installEventListenerShim(host.g);

  return host;
}
