import {StubEventTarget} from "./stub-event-target.js";
import {StubStyle} from "./stub-style.js";

export class StubElement extends StubEventTarget {
  tagName: string;

  id = "";

  nodeType = 1;

  selectionStart: number | null = null;

  selectionEnd: number | null = null;

  className = "";

  value = "";

  innerHTML = "";

  scrollTop = 0;

  scrollLeft = 0;

  scrollHeight = 0;

  scrollWidth = 0;

  clientHeight = 0;

  clientWidth = 0;

  textContent: string | null = "";

  parentNode: StubElement | null = null;

  children: StubElement[] = [];

  style = new StubStyle();

  rect = {left: 0, top: 0, width: 100, height: 40};

  private attrs: Record<string, string> = {};

  constructor(
    tagName: string,
    private doc: StubDocument,
  ) {
    super();
    this.tagName = tagName;
  }

  get parentElement(): StubElement | null {
    return this.parentNode;
  }

  get firstChild(): StubElement | null {
    return this.children[0] ?? null;
  }

  setAttribute(name: string, value: string): void {
    this.attrs[name] = value;
  }

  removeAttribute(name: string): void {
    delete this.attrs[name];
  }

  getAttribute(name: string): string | null {
    return this.attrs[name] ?? null;
  }

  hasAttribute(name: string): boolean {
    return name in this.attrs;
  }

  appendChild(child: StubElement): StubElement {
    child.parentNode?.removeChild(child);
    this.children.push(child);
    child.parentNode = this;

    return child;
  }

  insertBefore(child: StubElement, before: StubElement | null): StubElement {
    child.parentNode?.removeChild(child);
    const idx = before ? this.children.indexOf(before) : -1;
    if (idx >= 0) this.children.splice(idx, 0, child);
    else this.children.push(child);

    child.parentNode = this;

    return child;
  }

  removeChild(child: StubElement): StubElement {
    const idx = this.children.indexOf(child);
    if (idx >= 0) this.children.splice(idx, 1);

    child.parentNode = null;

    return child;
  }

  contains(other: StubElement | null): boolean {
    for (let n: StubElement | null = other; n; n = n.parentNode) {
      if (n === this) return true;
    }

    return false;
  }

  getBoundingClientRect() {
    const {left, top, width, height} = this.rect;

    return {left, top, right: left + width, bottom: top + height, width, height};
  }

  focus(): void {
    this.doc.activeElement = this;
  }

  blur(): void {
    if (this.doc.activeElement === this) this.doc.activeElement = null;
  }

  setSelectionRange(start: number, end: number): void {
    this.selectionStart = start;
    this.selectionEnd = end;
  }

  scrolledIntoView: unknown[] = [];

  scrollIntoView(opts?: unknown): void {
    this.scrolledIntoView.push(opts);
  }

  remove(): void {
    this.parentNode?.removeChild(this);
  }

  querySelector(): StubElement | null {
    return null;
  }
}

export class StubDocument extends StubEventTarget {
  activeElement: StubElement | null = null;

  pointTarget: StubElement | null = null;

  body: StubElement;

  head: StubElement;

  documentElement: StubElement;

  constructor() {
    super();
    this.body = new StubElement("body", this);
    this.head = new StubElement("head", this);
    this.documentElement = new StubElement("html", this);
  }

  createElement(tag: string): StubElement {
    return new StubElement(tag, this);
  }

  elementFromPoint(): StubElement | null {
    return this.pointTarget;
  }
}
