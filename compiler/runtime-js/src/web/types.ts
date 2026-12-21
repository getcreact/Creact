export interface CrClientPoint {
  clientX: number;
  clientY: number;
}

export interface CrPoint {
  x: number;
  y: number;
}

export interface CrSize {
  w: number;
  h: number;
}

export interface CrDomRect {
  left: number;
  top: number;
  right: number;
  bottom: number;
  width: number;
  height: number;
}

interface CrDomStyle {
  setProperty(name: string, value: string, priority?: string): void;

  removeProperty(name: string): string;

  cssText: string;
}

export type CrDeclarations = Record<string, string>;

export interface CrDomEventLike {
  type: string;
  target: CrDomElement | null;
  currentTarget: CrDomElement | null;
  clientX: number;
  clientY: number;
  button: number;
  buttons?: number;
  detail?: number;
  pointerId?: number;
  pointerType?: string;
  timeStamp?: number;
  key: string;
  code: string;
  ctrlKey: boolean;
  shiftKey: boolean;
  altKey: boolean;
  metaKey: boolean;
  data: string | null;
  dataTransfer?: {getData(format: string): string} | null;
  inputType: string;
  repeat: boolean;
  isComposing?: boolean;
  keyCode?: number;
  deltaX?: number;
  deltaY: number;
  deltaMode?: number;
  clipboardData?: {getData(format: string): string} | null;

  getModifierState?(key: string): boolean;

  preventDefault(): void;

  stopPropagation(): void;

  stopImmediatePropagation?(): void;
}

export type CrDomListener = (event: CrDomEventLike) => void;

export interface CrDomEventTarget {
  addEventListener(type: string, listener: CrDomListener, options?: unknown): void;

  removeEventListener(type: string, listener: CrDomListener, options?: unknown): void;
}

export interface CrDomStorage {
  getItem(key: string): string | null;

  setItem(key: string, value: string): void;

  removeItem(key: string): void;
}

interface CrDomHistory {
  replaceState(data: unknown, title: string, url?: string): void;
}

interface CrDomNode {
  nodeType: number;
  parentNode: CrDomNode | null;
  firstChild: CrDomNode | null;
  textContent: string | null;

  appendChild(child: CrDomNode): CrDomNode;

  removeChild(child: CrDomNode): CrDomNode;

  insertBefore(child: CrDomNode, before: CrDomNode | null): CrDomNode;

  contains(other: CrDomNode | null): boolean;
}

export interface CrDomElement extends CrDomNode {
  tagName: string;
  id: string;
  className: string;
  style: CrDomStyle;
  value: string;
  selectionStart: number | null;
  selectionEnd: number | null;
  scrollTop: number;
  scrollLeft: number;
  scrollHeight: number;
  scrollWidth: number;
  clientHeight: number;
  clientWidth: number;
  children: ArrayLike<CrDomElement>;
  innerHTML: string;
  parentElement: CrDomElement | null;

  setAttribute(name: string, value: string): void;

  removeAttribute(name: string): void;

  getAttribute(name: string): string | null;

  hasAttribute(name: string): boolean;

  getBoundingClientRect(): CrDomRect;

  getClientRects?(): ArrayLike<CrDomRect>;

  addEventListener(type: string, listener: CrDomListener, options?: unknown): void;

  removeEventListener(type: string, listener: CrDomListener, options?: unknown): void;

  focus(options?: unknown): void;

  blur(): void;

  scrollIntoView?(options?: unknown): void;

  setSelectionRange(start: number, end: number): void;

  querySelector(selector: string): CrDomElement | null;

  remove(): void;
}

export interface CrDomDocument {
  head: CrDomElement;
  body: CrDomElement;
  documentElement: CrDomElement;
  activeElement: CrDomElement | null;

  createElement(tag: string): CrDomElement;

  createTextNode(text: string): CrDomNode;

  getElementById(id: string): CrDomElement | null;

  querySelector(selector: string): CrDomElement | null;

  elementFromPoint(x: number, y: number): CrDomElement | null;

  addEventListener(type: string, listener: CrDomListener, options?: unknown): void;

  removeEventListener(type: string, listener: CrDomListener, options?: unknown): void;
}

export interface CrDomMediaQueryList {
  readonly matches: boolean;

  addEventListener?(type: "change", listener: () => void): void;

  removeEventListener?(type: "change", listener: () => void): void;
}

export interface CrDomWindow {
  innerWidth: number;
  innerHeight: number;
  devicePixelRatio: number;
  document: CrDomDocument;
  location: {href: string; search: string; origin: string};
  localStorage?: CrDomStorage;
  history?: CrDomHistory;

  addEventListener(type: string, listener: CrDomListener, options?: unknown): void;

  removeEventListener(type: string, listener: CrDomListener, options?: unknown): void;

  fetch(url: string, init?: unknown): Promise<{ok: boolean; status: number; text(): Promise<string>}>;

  matchMedia(query: string): CrDomMediaQueryList;

  requestAnimationFrame(callback: (timestamp: number) => void): number;

  cancelAnimationFrame(handle: number): void;
}
