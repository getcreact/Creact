import mergePropDiff from "../../reconciler/wire/prop-diff.js";
import {normalizeVars, writeVars} from "../../theme/write-vars.js";
import type {CrEngineDriver} from "../../types/shims.js";
import type {CrLayoutMode} from "../modules.js";
import type {CrDomDocument, CrDomElement} from "../types.js";
import applyNodeProps from "./apply.js";
import {HANDLE_ATTRIBUTE, createNode, detachFromParent, parseProps, primitiveType} from "./node.js";
import {applyTextRuns, textRunSpans} from "./text-runs.js";
import type {CrWebNode} from "./types.js";

interface CrWebEngineOptions {
  readonly document: CrDomDocument;
  readonly stage: CrDomElement;
  readonly assetsBase: string;
  readonly layoutMode?: CrLayoutMode;
}

type CrNodeListener = (node: CrWebNode) => void;

type CrFocusListener = (node: CrWebNode, focused: boolean) => void;

function notifyAll<A extends unknown[]>(listeners: readonly ((...args: A) => void)[], what: string, ...args: A): void {
  for (const listener of listeners) {
    try {
      listener(...args);
    } catch (error) {
      console.error(`creact/web: ${what} listener threw`, error);
    }
  }
}

export class WebEngine implements CrEngineDriver {
  readonly stage: CrDomElement;

  private readonly document: CrDomDocument;

  private readonly assetsBase: string;

  private readonly layoutMode: CrLayoutMode;

  private readonly nodes = new Map<number, CrWebNode>();

  private readonly destroyListeners: CrNodeListener[] = [];

  private readonly focusListeners: CrFocusListener[] = [];

  private nextHandle = 1;

  private rootHandle = 0;

  private changes = 0;

  constructor(options: CrWebEngineOptions) {
    this.document = options.document;
    this.stage = options.stage;
    this.assetsBase = options.assetsBase;
    this.layoutMode = options.layoutMode ?? "browser";
  }

  node(handle: number): CrWebNode | null {
    return this.nodes.get(handle) ?? null;
  }

  nodeForElement(element: CrDomElement | null): CrWebNode | null {
    for (let current = element; current; current = current.parentElement) {
      const handle = current.getAttribute?.(HANDLE_ATTRIBUTE);
      const node = handle ? this.nodes.get(Number(handle)) : undefined;
      if (node) return node;
    }

    return null;
  }

  root(): CrWebNode | null {
    return this.nodes.get(this.rootHandle) ?? null;
  }

  isAlive(node: CrWebNode): boolean {
    return this.nodes.get(node.handle) === node;
  }

  changeCount(): number {
    return this.changes;
  }

  isAttached(node: CrWebNode): boolean {
    const root = this.root();
    for (let current: CrWebNode | null = node; current; current = current.parent) {
      if (current === root) return true;
    }

    return false;
  }

  onNodeDestroyed(listener: CrNodeListener): void {
    this.destroyListeners.push(listener);
  }

  onFocusRequested(listener: CrFocusListener): void {
    this.focusListeners.push(listener);
  }

  createPrimitive(type: string, propsJSON: string): number {
    const handle = this.nextHandle++;
    const props = parseProps(propsJSON, "createPrimitive") ?? {};
    const node = createNode(this.document, handle, primitiveType(type), props);
    this.nodes.set(handle, node);
    this.apply(node);

    return handle;
  }

  destroyPrimitive(handle: number): void {
    const node = this.nodes.get(handle);
    if (!node) return;

    this.changes++;
    this.forget(node);
    detachFromParent(node);
  }

  setProps(handle: number, propsJSON: string): void {
    const node = this.nodes.get(handle);
    const diff = node ? parseProps(propsJSON, "setProps") : null;
    if (!node || !diff) return;

    mergePropDiff(node.props, diff);
    this.apply(node);
  }

  appendChild(parent: number, child: number): void {
    this.insertBefore(parent, child, 0);
  }

  insertBefore(parent: number, child: number, before: number): void {
    const parentNode = this.nodes.get(parent);
    const childNode = this.nodes.get(child);
    if (!parentNode || !childNode) return;

    this.changes++;
    detachFromParent(childNode);
    const beforeNode = this.nodes.get(before);
    const index = beforeNode ? parentNode.children.indexOf(beforeNode) : -1;
    if (index >= 0) parentNode.children.splice(index, 0, childNode);
    else parentNode.children.push(childNode);

    childNode.parent = parentNode;
    parentNode.element.insertBefore(childNode.element, beforeNode ? beforeNode.element : null);
    if (this.isAttached(parentNode)) this.applyPendingFocus(childNode);
  }

  removeChild(parent: number, child: number): void {
    const parentNode = this.nodes.get(parent);
    const childNode = this.nodes.get(child);
    if (!parentNode || !childNode || childNode.parent !== parentNode) return;

    this.changes++;
    detachFromParent(childNode);
  }

  setRoot(handle: number): void {
    const node = this.nodes.get(handle);
    if (!node) return;

    this.changes++;
    this.rootHandle = handle;
    if (this.stage.firstChild === node.element) return;

    while (this.stage.firstChild) this.stage.removeChild(this.stage.firstChild);
    this.stage.appendChild(node.element);
    this.applyPendingFocus(node);
  }

  setVars(varsJSON: string, replace?: boolean): void {
    let incoming: Record<string, unknown>;
    try {
      incoming = JSON.parse(varsJSON) as Record<string, unknown>;
    } catch (error) {
      console.error("creact/web: bad vars JSON", error, varsJSON);

      return;
    }

    this.changes++;
    writeVars(normalizeVars(incoming), replace === true);
  }

  private forget(node: CrWebNode): void {
    this.nodes.delete(node.handle);
    notifyAll(this.destroyListeners, "node destroy", node);
    for (const child of node.children) this.forget(child);
    for (const span of textRunSpans(node)) if (this.isAlive(span)) this.forget(span);
  }

  private applyPendingFocus(node: CrWebNode): void {
    if (node.type === "textinput" && node.props.focused === true) this.apply(node);

    for (const child of node.children) this.applyPendingFocus(child);
  }

  private requestFocus = (target: CrWebNode, focused: boolean): void => {
    notifyAll(this.focusListeners, "focus", target, focused);
  };

  private apply(node: CrWebNode): void {
    this.changes++;
    const requestFocus = this.isAttached(node) ? this.requestFocus : null;
    applyNodeProps(node, this.assetsBase, this.layoutMode, this.document, requestFocus);
    if (node.type === "text") applyTextRuns(node, this.document, (handle) => this.nodes.get(handle) ?? null);
  }
}
