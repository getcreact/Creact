import {SUPPORTED_EVENT_PROPS} from "./event-specs.js";

const ELEMENT_DISPATCHED_PROPS: readonly string[] = ["onLoad", "onError", "onToggle", "onClose", "onCancel", "onInvalid"];

export const HANDLED_EVENT_PROPS: ReadonlySet<string> = new Set([...SUPPORTED_EVENT_PROPS, ...ELEMENT_DISPATCHED_PROPS]);

export function isHandledEventProp(prop: string): boolean {
  return HANDLED_EVENT_PROPS.has(prop.endsWith("Capture") ? prop.slice(0, -"Capture".length) : prop);
}
