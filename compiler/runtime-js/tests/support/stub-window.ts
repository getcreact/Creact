import {type StubListener, stubEvent} from "./stub-event-target.js";
import {StubDocument} from "./stub-element.js";

const WINDOW_KEYS = [
  "document",
  "addEventListener",
  "removeEventListener",
  "requestAnimationFrame",
  "cancelAnimationFrame",
  "innerWidth",
  "innerHeight",
  "devicePixelRatio",
  "location",
  "history",
  "localStorage",
  "fetch",
  "matchMedia",
] as const;

export interface StubWindow {
  doc: StubDocument;
  listeners: Map<string, StubListener[]>;
  colorSchemeListeners: StubListener[];

  fire(type: string, ev: Record<string, unknown>): void;

  setDarkScheme(dark: boolean): void;

  restore(): void;
}

export function installStubWindow(): StubWindow {
  const g = globalThis as unknown as Record<string, unknown>;
  const saved = new Map<string, unknown>();
  for (const key of WINDOW_KEYS) if (key in g) saved.set(key, g[key]);

  const doc = new StubDocument();
  const listeners = new Map<string, StubListener[]>();
  const colorSchemeListeners: StubListener[] = [];
  let dark = false;
  const darkQuery = {
    get matches() {
      return dark;
    },
    addEventListener: (_type: string, cb: StubListener) => colorSchemeListeners.push(cb),
    removeEventListener: (_type: string, cb: StubListener) => {
      const idx = colorSchemeListeners.indexOf(cb);
      if (idx >= 0) colorSchemeListeners.splice(idx, 1);
    },
  };

  g.document = doc;
  g.addEventListener = (type: string, cb: StubListener) => {
    const list = listeners.get(type) ?? [];
    list.push(cb);
    listeners.set(type, list);
  };
  g.removeEventListener = (type: string, cb: StubListener) => {
    const list = listeners.get(type) ?? [];
    const idx = list.indexOf(cb);
    if (idx >= 0) list.splice(idx, 1);
  };
  g.requestAnimationFrame = undefined;
  g.cancelAnimationFrame = undefined;
  g.innerWidth = 800;
  g.innerHeight = 600;
  g.devicePixelRatio = 1;
  g.location = {href: "http://localhost/", search: "", origin: "http://localhost"};
  g.history = undefined;
  g.localStorage = undefined;
  g.matchMedia = (query: string) => (query === "(prefers-color-scheme: dark)" ? darkQuery : {matches: false});

  return {
    doc,
    listeners,
    colorSchemeListeners,
    fire(type, ev) {
      const base = {
        type,
        target: null,
        currentTarget: null,
        preventDefault() {},
        stopPropagation() {},
        ...ev,
      };
      for (const cb of [...(listeners.get(type) ?? [])]) cb(stubEvent(base));
    },
    setDarkScheme(value) {
      dark = value;
      for (const cb of [...colorSchemeListeners]) cb(stubEvent({type: "change"}));
    },
    restore() {
      for (const key of WINDOW_KEYS) {
        if (saved.has(key)) g[key] = saved.get(key);
        else delete g[key];
      }
    },
  };
}
