import type {CrEventHandler, CrEventHandlerMap} from "./instance-types.js";

export const EVENT_PROP_PREFIX = "on";

function isUpperAsciiCode(code: number): boolean {
  return code >= 65 && code <= 90;
}

export function isEventProp(key: string): boolean {
  if (key.length <= EVENT_PROP_PREFIX.length || !key.startsWith(EVENT_PROP_PREFIX)) return false;

  return isUpperAsciiCode(key.charCodeAt(EVENT_PROP_PREFIX.length));
}

export function collectEventHandlers(props: Record<string, unknown>): CrEventHandlerMap | null {
  let handlers: CrEventHandlerMap | null = null;
  for (const key in props) {
    const handler = props[key];
    if (typeof handler !== "function" || !isEventProp(key)) continue;

    handlers ??= {};
    handlers[key] = handler as CrEventHandler;
  }

  return handlers;
}
