import type {CrInstance} from "../reconciler/instance-types.js";
import {currentFocusHandle} from "../reconciler/pseudo-state.js";
import {type CrElement, elementFor, elementForHandle, queryIn} from "./element.js";
import {setOwnerDocument} from "./owner-document.js";
import {addElementListener, DOCUMENT_KEY, removeElementListener} from "./listener-registry.js";
import {findElements, rootContainers} from "./tree.js";
import type {CrDomListener, CrDomListenerOptions} from "./types.js";
import {warnOnce} from "./warn.js";

type CrWindowLike = {
  addEventListener?: (type: string, listener: unknown, options?: unknown) => void;
  removeEventListener?: (type: string, listener: unknown, options?: unknown) => void;
  dispatchEvent?: (event: unknown) => boolean;
};

const ELEMENT_ROUTED: ReadonlySet<string> = new Set([
  "pointerdown",
  "pointerup",
  "pointermove",
  "pointercancel",
  "pointerover",
  "pointerout",
  "mousedown",
  "mouseup",
  "mousemove",
  "mouseover",
  "mouseout",
  "click",
  "auxclick",
  "dblclick",
  "contextmenu",
  "focusin",
  "focusout",
  "focus",
  "blur",
  "input",
  "change",
  "beforeinput",
  "compositionstart",
  "compositionupdate",
  "compositionend",
  "wheel",
  "lostpointercapture",
  "gotpointercapture",
]);

function windowRegistry(): CrWindowLike | null {
  const windowLike = (globalThis as {window?: CrWindowLike}).window;

  return windowLike && typeof windowLike.addEventListener === "function" ? windowLike : null;
}

function firstRoot(): CrElement | null {
  const root = rootContainers()[0];

  return root ? elementFor(root) : null;
}

function allTopLevel(): CrInstance[] {
  return rootContainers().flatMap((root) => root.children);
}

export const creactDocument = {
  nodeType: 9,
  nodeName: "#document",
  readyState: "complete",
  get activeElement(): CrElement | null {
    const handle = currentFocusHandle();
    const focused = handle === null ? null : elementForHandle(handle);

    return focused ?? firstRoot();
  },
  get body(): CrElement | null {
    return firstRoot();
  },
  get documentElement(): CrElement | null {
    return firstRoot();
  },
  get defaultView(): unknown {
    return (globalThis as {window?: unknown}).window ?? globalThis;
  },
  hasFocus(): boolean {
    const state = globalThis.__cr_native?.getWindowState?.();
    if (state) return state.focused;

    const viewport = globalThis.__cr_viewport as {focused?: boolean} | undefined;

    return viewport?.focused !== false;
  },
  getElementById(id: string): CrElement | null {
    const wanted = String(id);
    const [found] = findElements(allTopLevel(), (node) => node.rawProps.id === wanted, true);

    return found ? elementFor(found) : null;
  },
  querySelector(selector: string): CrElement | null {
    return queryIn(allTopLevel(), selector, true)[0] ?? null;
  },
  querySelectorAll(selector: string): CrElement[] {
    return queryIn(allTopLevel(), selector, false);
  },
  getElementsByClassName(names: string): CrElement[] {
    return firstRoot()?.getElementsByClassName(names) ?? [];
  },
  getElementsByTagName(tag: string): CrElement[] {
    return queryIn(allTopLevel(), tag, false);
  },
  contains(other: unknown): boolean {
    return rootContainers().some((root) => elementFor(root).contains(other));
  },
  createElement(tag: string): never {
    warnOnce(`document.createElement('${tag}') is not supported on native: render the element with React`);
    throw new Error(`creact: document.createElement('${tag}') is not supported on native`);
  },
  addEventListener(type: string, listener: CrDomListener | null, options?: CrDomListenerOptions): void {
    if (!listener) return;

    if (ELEMENT_ROUTED.has(type)) addElementListener(DOCUMENT_KEY, type, listener, options);
    else windowRegistry()?.addEventListener?.(type, listener, options);
  },
  removeEventListener(type: string, listener: CrDomListener | null, options?: CrDomListenerOptions): void {
    if (!listener) return;

    if (ELEMENT_ROUTED.has(type)) removeElementListener(DOCUMENT_KEY, type, listener, options);
    else windowRegistry()?.removeEventListener?.(type, listener, options);
  },
  dispatchEvent(event: {type: string}): boolean {
    return windowRegistry()?.dispatchEvent?.(event) ?? true;
  },
};

export type CrDocument = typeof creactDocument;

setOwnerDocument(creactDocument);

const DOCUMENT_PROPS = Object.getOwnPropertyNames(creactDocument);

function isBrowserDocument(doc: Record<string, unknown> | undefined): boolean {
  return !!doc && typeof doc.createElement === "function" && "nodeType" in doc && !doc.__crDocument;
}

export function installDocument(globals: Record<string, unknown> = globalThis as Record<string, unknown>): void {
  const existing = globals.document as Record<string, unknown> | undefined;
  if (isBrowserDocument(existing)) return;

  const doc: Record<string, unknown> = existing && typeof existing === "object" ? existing : {};
  for (const name of DOCUMENT_PROPS) {
    const desc = Object.getOwnPropertyDescriptor(creactDocument, name)!;
    Object.defineProperty(doc, name, {...desc, configurable: true});
  }

  Object.defineProperty(doc, "__crDocument", {value: true, configurable: true});
  globals.document = doc;
  setOwnerDocument(doc);
}
