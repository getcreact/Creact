import {type CrEventSpec, eventSpecFor} from "../../src/reconciler/event-specs.js";

export const WIRE_TYPES = [
  "pointerDown",
  "pointerUp",
  "pointerMove",
  "pointerCancel",
  "pointerOver",
  "pointerOut",
  "pointerEnter",
  "pointerLeave",
  "gotPointerCapture",
  "lostPointerCapture",
  "mouseDown",
  "mouseUp",
  "mouseMove",
  "mouseOver",
  "mouseOut",
  "mouseEnter",
  "mouseLeave",
  "click",
  "auxClick",
  "doubleClick",
  "contextMenu",
  "wheel",
  "scroll",
  "keyDown",
  "keyUp",
  "keyPress",
  "focus",
  "blur",
  "textInput",
  "input",
  "change",
  "select",
  "submit",
  "reset",
  "compositionStart",
  "compositionUpdate",
  "compositionEnd",
  "copy",
  "cut",
  "paste",
  "transitionrun",
  "transitionstart",
  "transitionend",
  "transitioncancel",
  "animationstart",
  "animationiteration",
  "animationend",
  "animationcancel",
];

export const NOT_CANCELABLE = [
  "pointerCancel",
  "pointerEnter",
  "pointerLeave",
  "gotPointerCapture",
  "lostPointerCapture",
  "mouseEnter",
  "mouseLeave",
  "scroll",
  "focus",
  "blur",
  "input",
  "change",
  "select",
  "compositionUpdate",
  "compositionEnd",
  "transitionrun",
  "transitionstart",
  "transitionend",
  "transitioncancel",
  "animationstart",
  "animationiteration",
  "animationend",
  "animationcancel",
];

export const NOT_BUBBLING = ["pointerEnter", "pointerLeave", "mouseEnter", "mouseLeave", "scroll"];

export function specOf(wireType: string): CrEventSpec {
  const spec = eventSpecFor(wireType);
  if (!spec) throw new Error(`no event spec for ${wireType}`);

  return spec;
}

export function wireTypesWhere(matches: (spec: CrEventSpec) => boolean): string[] {
  return WIRE_TYPES.filter((wireType) => matches(specOf(wireType)));
}
