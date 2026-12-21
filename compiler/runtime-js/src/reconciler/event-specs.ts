import {EVENT_PROP_PREFIX} from "./event-handlers.js";

export interface CrEventSpec {
  readonly type: string;
  readonly prop: string;
  readonly handlerProps: readonly string[];
  readonly captureProps: readonly string[];
  readonly bubbles: boolean;
  readonly cancelable: boolean;
  readonly windowType: string | null;
  readonly skipWhenDisabled?: boolean;
  readonly followUps?: readonly string[];
  readonly leadIns?: readonly string[];
}

type CrEventSpecDefaults = Pick<CrEventSpec, "bubbles" | "cancelable" | "windowType">;

type CrEventSpecExtra = Partial<Omit<CrEventSpec, "type" | "prop" | "handlerProps" | "captureProps">> & {readonly aliases?: readonly string[]};

export function makeEventSpec(type: string, prop: string, defaults: CrEventSpecDefaults, {aliases = [], ...extra}: CrEventSpecExtra): CrEventSpec {
  return {type, prop, handlerProps: [prop, ...aliases], captureProps: [`${prop}Capture`], ...defaults, ...extra};
}

function bubbling(type: string, prop: string, extra: CrEventSpecExtra = {}): CrEventSpec {
  return makeEventSpec(type, prop, {bubbles: true, cancelable: true, windowType: type}, extra);
}

function targetOnly(type: string, prop: string, extra: CrEventSpecExtra = {}): CrEventSpec {
  return makeEventSpec(type, prop, {bubbles: false, cancelable: false, windowType: null}, extra);
}

function motion(type: string, prop: string): CrEventSpec {
  return makeEventSpec(type, prop, {bubbles: true, cancelable: false, windowType: null}, {});
}

const EVENT_SPECS: ReadonlyMap<string, CrEventSpec> = new Map(
  Object.entries({
    pointerDown: bubbling("pointerdown", "onPointerDown", {followUps: ["mouseDown"]}),
    pointerUp: bubbling("pointerup", "onPointerUp", {followUps: ["mouseUp"]}),
    pointerMove: bubbling("pointermove", "onPointerMove", {followUps: ["mouseMove"]}),
    pointerCancel: bubbling("pointercancel", "onPointerCancel", {cancelable: false}),
    pointerOver: bubbling("pointerover", "onPointerOver", {followUps: ["mouseOver"]}),
    pointerOut: bubbling("pointerout", "onPointerOut", {followUps: ["mouseOut"]}),
    pointerEnter: targetOnly("pointerenter", "onPointerEnter", {followUps: ["mouseEnter"]}),
    pointerLeave: targetOnly("pointerleave", "onPointerLeave", {followUps: ["mouseLeave"]}),
    gotPointerCapture: bubbling("gotpointercapture", "onGotPointerCapture", {cancelable: false}),
    lostPointerCapture: bubbling("lostpointercapture", "onLostPointerCapture", {cancelable: false}),
    mouseDown: bubbling("mousedown", "onMouseDown", {skipWhenDisabled: true}),
    mouseUp: bubbling("mouseup", "onMouseUp", {skipWhenDisabled: true}),
    mouseMove: bubbling("mousemove", "onMouseMove", {skipWhenDisabled: true}),
    mouseOver: bubbling("mouseover", "onMouseOver"),
    mouseOut: bubbling("mouseout", "onMouseOut"),
    mouseEnter: targetOnly("mouseenter", "onMouseEnter"),
    mouseLeave: targetOnly("mouseleave", "onMouseLeave"),
    click: bubbling("click", "onClick", {skipWhenDisabled: true}),
    auxClick: bubbling("auxclick", "onAuxClick"),
    doubleClick: bubbling("dblclick", "onDoubleClick", {skipWhenDisabled: true}),
    contextMenu: bubbling("contextmenu", "onContextMenu"),
    wheel: bubbling("wheel", "onWheel"),
    scroll: targetOnly("scroll", "onScroll"),
    keyDown: bubbling("keydown", "onKeyDown", {followUps: ["keyPress"]}),
    keyUp: bubbling("keyup", "onKeyUp"),
    keyPress: bubbling("keypress", "onKeyPress"),
    focus: bubbling("focus", "onFocus", {cancelable: false, windowType: "focusin"}),
    blur: bubbling("blur", "onBlur", {cancelable: false, windowType: "focusout"}),
    textInput: bubbling("beforeinput", "onBeforeInput", {aliases: ["onTextInput"]}),
    input: bubbling("input", "onInput", {cancelable: false}),
    change: bubbling("change", "onChange", {cancelable: false, leadIns: ["input"]}),
    select: bubbling("select", "onSelect", {cancelable: false}),
    submit: bubbling("submit", "onSubmit"),
    reset: bubbling("reset", "onReset"),
    compositionStart: bubbling("compositionstart", "onCompositionStart"),
    compositionUpdate: bubbling("compositionupdate", "onCompositionUpdate", {cancelable: false}),
    compositionEnd: bubbling("compositionend", "onCompositionEnd", {cancelable: false}),
    copy: bubbling("copy", "onCopy"),
    cut: bubbling("cut", "onCut"),
    paste: bubbling("paste", "onPaste"),
    transitionrun: motion("transitionrun", "onTransitionRun"),
    transitionstart: motion("transitionstart", "onTransitionStart"),
    transitionend: motion("transitionend", "onTransitionEnd"),
    transitioncancel: motion("transitioncancel", "onTransitionCancel"),
    animationstart: motion("animationstart", "onAnimationStart"),
    animationiteration: motion("animationiteration", "onAnimationIteration"),
    animationend: motion("animationend", "onAnimationEnd"),
    animationcancel: motion("animationcancel", "onAnimationCancel"),
  }),
);

export function eventSpecFor(wireType: string): CrEventSpec | undefined {
  return EVENT_SPECS.get(wireType);
}

export const SUPPORTED_EVENT_PROPS: ReadonlySet<string> = new Set([...EVENT_SPECS.values()].flatMap((spec) => spec.handlerProps));

export function handlerPropFor(eventType: string): string {
  return eventSpecFor(eventType)?.prop ?? `${EVENT_PROP_PREFIX}${eventType.charAt(0).toUpperCase()}${eventType.slice(1)}`;
}
