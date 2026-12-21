import type {CrInstance} from "../reconciler/instance-types.js";
import {tagOf} from "../reconciler/style/element-tag.js";
import {FORM_CONTROL_TAGS} from "../reconciler/elements/tags.js";
import type {CrNodeHandle} from "../reconciler/types.js";
import type {CrValidityState} from "../reconciler/validity-types.js";
import type {CrClassList} from "./attributes.js";
import {isTextInput} from "./controls.js";
import installAttributeMembers from "./element-attribute-members.js";
import installEventMembers from "./element-event-members.js";
import installFormMembers from "./element-form-members.js";
import installElementMembers from "./element-members.js";
import installScrollMembers from "./element-scroll-members.js";
import installSelectionMembers from "./element-selection-members.js";
import installTreeMembers from "./element-tree-members.js";
import installValidityMembers from "./element-validity-members.js";
import type {CrDOMRect} from "./geometry.js";
import {CR_HANDLE} from "./handle.js";
import {currentOwnerDocument} from "./owner-document.js";
import type {CrScrollIntoViewOptions, CrScrollToOptions} from "./scroll.js";
import {parseSelector, selectorMatches} from "./selector.js";
import {type CrDomNode, domNodeForHandle, findElements, isConnected, isRoot, propsOf, textOf} from "./tree.js";
import type {CrDispatchedEvent, CrDomListener, CrDomListenerOptions, CrFocusOptions} from "./types.js";

const PRIMITIVE_TAGS: Readonly<Record<string, string>> = {
  box: "div",
  text: "span",
  textinput: "input",
  image: "img",
  nineslice: "img",
  sprite: "img",
  svg: "svg",
};

export class CrElement {
  readonly __crNode: CrDomNode;

  readonly nodeType = 1;

  declare readonly nodeName: string;
  declare readonly innerText: string;
  declare readonly parentNode: CrElement | null;
  declare readonly childNodes: CrElement[];
  declare readonly firstChild: CrElement | null;
  declare readonly lastChild: CrElement | null;
  declare readonly nextSibling: CrElement | null;
  declare readonly previousSibling: CrElement | null;
  declare readonly webkitMatchesSelector: (selector: string) => boolean;
  declare readonly getElementsByTagName: (tag: string) => CrElement[];
  declare readonly scroll: (optionsOrX?: CrScrollToOptions | number, y?: number) => void;

  declare readonly id: string;
  declare readonly title: string;
  declare readonly name: string;
  declare readonly placeholder: string;
  declare readonly disabled: boolean;
  declare readonly multiple: boolean;
  declare readonly readOnly: boolean;

  declare readonly offsetWidth: number;
  declare readonly offsetHeight: number;
  declare readonly offsetLeft: number;
  declare readonly offsetTop: number;
  declare readonly clientWidth: number;
  declare readonly clientHeight: number;
  declare readonly clientLeft: number;
  declare readonly clientTop: number;
  declare readonly scrollWidth: number;
  declare readonly scrollHeight: number;

  declare readonly showModal: () => void;
  declare readonly show: () => void;
  declare readonly close: (returnValue?: string) => void;
  declare readonly requestClose: (returnValue?: string) => void;
  declare readonly submit: () => void;
  declare readonly reset: () => void;

  declare readonly className: string;
  declare readonly classList: CrClassList;
  declare readonly dataset: Record<string, string>;
  declare readonly style: Record<string, unknown>;
  declare readonly getAttribute: (name: string) => string | null;
  declare readonly hasAttribute: (name: string) => boolean;
  declare readonly getAttributeNames: () => string[];
  declare readonly setAttribute: (name: string, value: string) => void;
  declare readonly removeAttribute: (name: string) => void;
  declare readonly toggleAttribute: (name: string) => boolean;

  declare readonly parentElement: CrElement | null;
  declare readonly children: CrElement[];
  declare readonly childElementCount: number;
  declare readonly firstElementChild: CrElement | null;
  declare readonly lastElementChild: CrElement | null;
  declare readonly nextElementSibling: CrElement | null;
  declare readonly previousElementSibling: CrElement | null;
  declare readonly contains: (other: unknown) => boolean;
  declare readonly matches: (selector: string) => boolean;
  declare readonly closest: (selector: string) => CrElement | null;
  declare readonly querySelector: (selector: string) => CrElement | null;
  declare readonly querySelectorAll: (selector: string) => CrElement[];
  declare readonly getElementsByClassName: (names: string) => CrElement[];
  declare readonly appendChild: <T>(child: T) => T;
  declare readonly removeChild: <T>(child: T) => T;
  declare readonly remove: () => void;

  declare readonly getBoundingClientRect: () => CrDOMRect;
  declare readonly getClientRects: () => CrDOMRect[];
  declare readonly offsetParent: CrElement | null;
  declare scrollTop: number;
  declare scrollLeft: number;
  declare readonly scrollTo: (optionsOrX?: CrScrollToOptions | number, y?: number) => void;
  declare readonly scrollBy: (optionsOrX?: CrScrollToOptions | number, y?: number) => void;
  declare readonly scrollIntoView: (arg?: boolean | CrScrollIntoViewOptions) => void;
  declare readonly scrollIntoViewIfNeeded: (center?: boolean) => void;

  declare readonly focus: (options?: CrFocusOptions) => void;
  declare readonly blur: () => void;
  declare readonly setPointerCapture: (pointerId: number) => void;
  declare readonly releasePointerCapture: (pointerId: number) => void;
  declare readonly hasPointerCapture: (pointerId: number) => boolean;
  declare readonly addEventListener: (type: string, listener: CrDomListener | null, options?: CrDomListenerOptions) => void;
  declare readonly removeEventListener: (type: string, listener: CrDomListener | null, options?: CrDomListenerOptions) => void;
  declare readonly dispatchEvent: (event: CrDispatchedEvent) => boolean;
  declare readonly click: () => void;

  declare readonly type: string;
  declare value: string;
  declare readonly defaultValue: string;
  declare checked: boolean;
  declare selectedIndex: number;
  declare readonly options: CrElement[];
  declare readonly selectedOptions: CrElement[];
  declare selected: boolean;
  declare open: boolean;
  declare returnValue: string;
  declare readonly requestSubmit: (submitter?: unknown) => void;
  declare readonly elements: CrElement[];

  declare selectionStart: number | null;
  declare selectionEnd: number | null;
  declare readonly selectionDirection: "forward" | "backward" | "none" | null;
  declare readonly setSelectionRange: (start: number, end: number, direction?: "forward" | "backward" | "none") => void;
  declare readonly select: () => void;

  declare readonly validity: CrValidityState | undefined;
  declare readonly validationMessage: string;
  declare readonly willValidate: boolean;
  declare readonly checkValidity: () => boolean;
  declare readonly reportValidity: () => boolean;
  declare readonly setCustomValidity: (message: string) => void;

  constructor(node: CrDomNode) {
    this.__crNode = node;
  }

  private get handle(): number {
    return this.__crNode.hostHandle;
  }

  get [CR_HANDLE](): CrNodeHandle {
    return this.handle as CrNodeHandle;
  }

  valueOf(): number {
    return this.handle;
  }

  [Symbol.toPrimitive](hint: string): number | string {
    return hint === "string" ? this.toString() : this.handle;
  }

  toString(): string {
    return `[object HTML${this.tagName.charAt(0)}${this.tagName.slice(1).toLowerCase()}Element]`;
  }

  get localName(): string {
    const node = this.__crNode;
    if (isRoot(node)) return "body";

    const tag = tagOf(node);
    if (tag) return tag;

    if (node.type === "textinput" && node.rawProps.multiline) return "textarea";

    return PRIMITIVE_TAGS[node.type] ?? node.type;
  }

  get tagName(): string {
    const local = this.localName;

    return local === "svg" ? local : local.toUpperCase();
  }

  get ownerDocument(): unknown {
    return currentOwnerDocument();
  }

  getRootNode(): unknown {
    return currentOwnerDocument();
  }

  get tabIndex(): number {
    const props = propsOf(this.__crNode);
    const declared = props.tabIndex;
    if (typeof declared === "number") return declared;

    const local = this.localName;
    const focusable = isTextInput(this.__crNode) || FORM_CONTROL_TAGS.has(local) || (local === "a" && props.href != null);

    return focusable ? 0 : -1;
  }

  get hidden(): boolean {
    return !isRoot(this.__crNode) && this.__crNode.hidden;
  }

  get textContent(): string {
    return textOf(this.__crNode);
  }

  get isConnected(): boolean {
    return isConnected(this.__crNode);
  }
}

installAttributeMembers(CrElement.prototype);
installTreeMembers(CrElement.prototype);
installScrollMembers(CrElement.prototype);
installEventMembers(CrElement.prototype);
installFormMembers(CrElement.prototype);
installSelectionMembers(CrElement.prototype);
installValidityMembers(CrElement.prototype);
installElementMembers(CrElement.prototype);

const elements = new WeakMap<CrDomNode, CrElement>();

export function elementFor(node: CrDomNode): CrElement {
  let element = elements.get(node);
  if (!element) {
    element = new CrElement(node);
    elements.set(node, element);
  }

  return element;
}

export function elementOrNull(node: CrDomNode | null | undefined): CrElement | null {
  return node ? elementFor(node) : null;
}

export function elementForHandle(handle: number): CrElement | null {
  return elementOrNull(domNodeForHandle(handle));
}

export function isCrElement(value: unknown): value is CrElement {
  return value instanceof CrElement;
}

export function nodeOf(value: unknown): CrDomNode | null {
  return value instanceof CrElement ? value.__crNode : null;
}

export function queryIn(nodes: readonly CrInstance[], selector: string, first: boolean, scope: CrDomNode | null = null): CrElement[] {
  const parsed = parseSelector(selector);

  return findElements(nodes, (node) => selectorMatches(parsed, node, scope), first).map(elementFor);
}
