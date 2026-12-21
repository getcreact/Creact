import {noteEventListener, QUIET_PROPS, quietTypeOfProp, setHandlerInterest} from "./event-interest.js";
import type {CrEventHandlerMap} from "./instance-types.js";

const TYPE_BY_PROP: ReadonlyMap<string, string> = new Map(
  QUIET_PROPS.flatMap((prop) => [
    [prop, quietTypeOfProp(prop)],
    [`${prop}Capture`, quietTypeOfProp(prop)],
  ]),
);

function noteHandlerProps(handlers: CrEventHandlerMap): void {
  for (const prop in handlers) {
    const type = TYPE_BY_PROP.get(prop);
    if (type) noteEventListener(type);
  }
}

export function installHandlerInterest(): void {
  setHandlerInterest(noteHandlerProps);
}
