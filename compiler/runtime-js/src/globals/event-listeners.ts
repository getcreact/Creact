import {type CrAddListenerOptions, type CrMutableGlobal, WindowPhase} from "./types.js";
import {type CrWindowCallback, currentWindow, WindowListenerRegistry} from "./window-listeners.js";

let active: WindowListenerRegistry | null = null;

function isWindowCallback(value: unknown): value is CrWindowCallback {
  return typeof value === "function" || (typeof value === "object" && value !== null);
}

export function dispatchWindowListeners(type: string, event: unknown, phase: WindowPhase = WindowPhase.Target): void {
  if (!active?.has(type)) return;

  const target = event as {currentTarget?: unknown};
  const previous = target.currentTarget;
  target.currentTarget = currentWindow();
  active.dispatch(type, event, phase);
  target.currentTarget = previous;
}

function assignMissing(target: Record<string, unknown>, methods: Readonly<Record<string, unknown>>): void {
  for (const name in methods) {
    if (typeof target[name] !== "function") target[name] = methods[name];
  }
}

function windowHidden(registry: WindowListenerRegistry): boolean {
  const state = globalThis.__cr_native?.getWindowState?.();
  if (state) return state.hidden;

  registry.trackVisibility();

  return registry.hidden;
}

function readOnlyGetter(get: () => unknown): PropertyDescriptor {
  return {get, configurable: true, enumerable: true};
}

function defineVisibility(doc: Record<string, unknown>, registry: WindowListenerRegistry): void {
  if ("hidden" in doc || "visibilityState" in doc) return;

  try {
    Object.defineProperties(doc, {
      hidden: readOnlyGetter(() => windowHidden(registry)),
      visibilityState: readOnlyGetter(() => (windowHidden(registry) ? "hidden" : "visible")),
    });
  } catch {}
}

function listenerMethods(registry: WindowListenerRegistry) {
  return {
    addEventListener: (type: string, listener: unknown, options?: CrAddListenerOptions): void => {
      if (typeof type === "string" && isWindowCallback(listener)) registry.add(type, listener, options);
    },
    removeEventListener: (type: string, listener: unknown, options?: CrAddListenerOptions): void => {
      if (typeof type === "string" && isWindowCallback(listener)) registry.remove(type, listener, options);
    },
    dispatchEvent: (event: {type?: string} | undefined): boolean => {
      if (!event || typeof event.type !== "string") return false;

      registry.dispatch(event.type, event);

      return true;
    },
  };
}

export function installEventListenerShim(globals: CrMutableGlobal): void {
  if (!globals.window) return;

  const win = globals.window as Record<string, unknown>;
  if (typeof win.addEventListener === "function") return;

  const registry = new WindowListenerRegistry(globals);
  active = registry;
  const methods = listenerMethods(registry);
  Object.assign(win, methods);

  if (!globals.document || typeof globals.document !== "object") globals.document = {};

  const doc = globals.document as Record<string, unknown>;
  assignMissing(doc, methods);
  defineVisibility(doc, registry);
}
