import type {CrFocusCause} from "../../reconciler/pseudo-state.js";
import type {WebEngine} from "../engine/engine.js";
import type {CrWebNode} from "../engine/types.js";
import type {CrDomDocument, CrDomElement, CrDomEventLike} from "../types.js";
import {focusWire} from "./event-json.js";
import {isDisabled} from "./paths.js";
import type {CrWireEvent} from "../../reconciler/event-types.js";
import type {CrVerdict} from "./types.js";

interface CrFocusHost {
  readonly engine: WebEngine;
  readonly stage: CrDomElement;
  readonly document: CrDomDocument;

  send(node: CrWebNode, wire: CrWireEvent): CrVerdict;
}

const SCROLL_NEAREST = {block: "nearest", inline: "nearest"};

const NO_SCROLL = {preventScroll: true};

export function activates(node: CrWebNode): boolean {
  return node.props.role === "button" || node.props.href != null;
}

function isFocusable(node: CrWebNode): boolean {
  const focusableKind = activates(node) || node.type === "textinput" || node.props.tabIndex != null;

  return focusableKind && !isDisabled(node);
}

function nearestFocusable(hit: CrWebNode): CrWebNode | null {
  for (let node: CrWebNode | null = hit; node; node = node.parent) if (isFocusable(node)) return node;

  return null;
}

function scrollIntoView(element: CrDomElement): void {
  try {
    element.scrollIntoView?.(SCROLL_NEAREST);
  } catch {
    return;
  }
}

export class FocusController {
  private focused: CrWebNode | null = null;

  private changes = 0;

  constructor(private readonly host: CrFocusHost) {}

  current(): CrWebNode | null {
    return this.focused;
  }

  changeCount(): number {
    return this.changes;
  }

  receivesNativeText(node: CrWebNode): boolean {
    return node.type === "textinput" && this.host.document.activeElement === node.element;
  }

  nativeTextTarget(): CrWebNode | null {
    return this.focused && this.receivesNativeText(this.focused) ? this.focused : null;
  }

  focusNode(node: CrWebNode | null, cause: CrFocusCause): void {
    this.set(node, cause);
    if (!node || this.focused !== node) return;

    this.syncDomFocus(node);
    if (cause !== "pointer") scrollIntoView(node.element);
  }

  focusFromPointer(hit: CrWebNode): void {
    const target = nearestFocusable(hit);
    if (target) {
      this.focusNode(target, "pointer");
    } else {
      this.set(null, "pointer");
      this.blurStageElement(null);
    }
  }

  set(next: CrWebNode | null, cause: CrFocusCause): void {
    if (this.focused === next) return;

    const previous = this.focused;
    this.focused = next;
    const change = ++this.changes;
    if (previous && this.host.engine.isAlive(previous)) {
      this.host.send(previous, focusWire("blur", cause, next?.handle ?? 0));
    }

    if (next && this.changes === change) {
      this.host.send(next, focusWire("focus", cause, previous?.handle ?? 0));
    }
  }

  onFocusRequested(node: CrWebNode, focused: boolean): void {
    if (focused) this.focusNode(node, "programmatic");
    else if (this.focused === node) this.set(null, "programmatic");
  }

  onFocusIn(event: CrDomEventLike): void {
    const node = this.host.engine.nodeForElement(event.target);
    if (!node || !this.host.engine.isAttached(node) || node === this.focused) return;

    this.set(node, "keyboard");
    if (this.focused === node) scrollIntoView(node.element);
  }

  forget(node: CrWebNode): void {
    if (this.focused === node) this.focused = null;
  }

  dropDetached(): void {
    if (this.focused && !this.host.engine.isAttached(this.focused)) this.focused = null;
  }

  private syncDomFocus(node: CrWebNode): void {
    const takesDomFocus = node.type === "textinput" || node.attrs.tabindex !== undefined;
    this.blurStageElement(takesDomFocus ? node.element : null);
    if (takesDomFocus && this.host.document.activeElement !== node.element) node.element.focus(NO_SCROLL);
  }

  private blurStageElement(keep: CrDomElement | null): void {
    const active = this.host.document.activeElement;
    if (active && active !== keep && active !== this.host.stage && this.host.stage.contains(active)) {
      active.blur();
    }
  }
}
