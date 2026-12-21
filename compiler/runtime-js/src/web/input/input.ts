import type {CrCursorState} from "../../native-api/types.js";
import type {CrInputListener, CrInputShim} from "../../types/shims.js";
import type {WebEngine} from "../engine/engine.js";
import type {CrWebNode} from "../engine/types.js";
import {TokenSubscribers} from "../subscribers.js";
import type {CrDomDocument, CrDomElement, CrDomEventLike, CrDomEventTarget, CrDomListener, CrDomWindow} from "../types.js";
import {type CrListenOptions, DomListeners} from "./dom-listeners.js";
import {scrollWire} from "./event-json.js";
import {DetachedSweep} from "./detached-sweep.js";
import {FocusController} from "./focus.js";
import {deliverToSubscribers} from "./input-delivery.js";
import {KeyboardRouter} from "./keyboard.js";
import {ancestryOf} from "./paths.js";
import {PointerTracker} from "./pointer.js";
import {NativeTextBridge} from "./text.js";
import type {CrWireEvent} from "../../reconciler/event-types.js";
import type {CrVerdict} from "./types.js";

interface CrWebInputOptions {
  readonly document: CrDomDocument;
  readonly window: CrDomWindow;
  readonly engine: WebEngine;
  readonly stage: CrDomElement;
  readonly getScale: () => number;
}

export class WebInput implements CrInputShim {
  private readonly document: CrDomDocument;

  private readonly window: CrDomWindow;

  private readonly engine: WebEngine;

  private readonly stage: CrDomElement;

  private readonly pointer: PointerTracker;

  private readonly focus: FocusController;

  private readonly keyboard: KeyboardRouter;

  private readonly subscribers = new TokenSubscribers<CrInputListener>("input subscriber");

  private readonly listeners = new DomListeners();

  private readonly detachedSweep: DetachedSweep;

  constructor(options: CrWebInputOptions) {
    const {document, window, engine, stage} = options;
    this.document = document;
    this.window = window;
    this.engine = engine;
    this.stage = stage;

    const send = (node: CrWebNode, wire: CrWireEvent): CrVerdict => this.send(node, wire);
    this.focus = new FocusController({engine, stage, document, send});
    this.pointer = new PointerTracker({
      engine,
      stage,
      document,
      window,
      scale: options.getScale,
      deliver: (node, wire) => this.deliver(node, wire),
      focusFromPointer: (hit) => this.focus.focusFromPointer(hit),
      focusChangeCount: () => this.focus.changeCount(),
    });
    this.detachedSweep = new DetachedSweep(engine, window, this.pointer, this.focus);
    this.keyboard = new KeyboardRouter({engine, focus: this.focus, sender: this.pointer.sender, send});

    engine.onNodeDestroyed((node) => this.forget(node));
    engine.onFocusRequested((node, focused) => this.focus.onFocusRequested(node, focused));
    this.installPointer();
    this.installKeyboard();
    new NativeTextBridge({
      stage,
      document,
      listen: (target, type, handler) => this.listen(target, type, handler),
      target: () => this.focus.nativeTextTarget(),
      send,
    });
    this.detachedSweep.start();
  }

  subscribe(listener: CrInputListener): number {
    return this.subscribers.subscribe(listener);
  }

  unsubscribe(token: number): void {
    this.subscribers.unsubscribe(token);
  }

  focusedNode(): CrWebNode | null {
    return this.focus.current();
  }

  cursorState(): CrCursorState {
    return this.pointer.cursorState();
  }

  focusHandle(handle: number): void {
    this.focus.focusNode(this.engine.node(handle), "programmatic");
  }

  dispose(): void {
    this.detachedSweep.stop();
    this.listeners.removeAll();
  }

  private listen(target: CrDomEventTarget, type: string, handler: CrDomListener, options: CrListenOptions = false): void {
    this.listeners.listen(target, type, handler, options);
  }

  private listenSwept(target: CrDomEventTarget, type: string, handler: CrDomListener): void {
    this.listen(target, type, (event) => {
      this.detachedSweep.sweep();
      handler(event);
    });
  }

  private installPointer(): void {
    const {pointer, stage} = this;

    this.listen(stage, "pointerdown", (event) => pointer.notePointer(event));
    this.listen(stage, "pointercancel", (event) => pointer.cancel(event));
    this.listenSwept(stage, "mousemove", (event) => pointer.move(event));
    this.listen(stage, "mouseleave", (event) => pointer.leave(event));
    this.listenSwept(stage, "mousedown", (event) => pointer.down(event));
    this.listenSwept(stage, "mouseup", (event) => pointer.up(event));
    this.listen(stage, "scroll", (event) => this.onScroll(event), true);
    this.listen(stage, "wheel", (event) => this.onWheel(event), {passive: false});
    this.listen(this.window, "mouseup", (event) => this.onWindowMouseUp(event));
    this.listen(this.document, "mousedown", (event) => this.onDocumentMouseDown(event));
    this.listen(this.document, "contextmenu", (event) => this.onContextMenu(event));
  }

  private installKeyboard(): void {
    this.listenSwept(this.window, "keydown", (event) => this.keyboard.onKeyDown(event));
    this.listenSwept(this.window, "keyup", (event) => this.keyboard.onKeyUp(event));
    this.listen(this.stage, "focusin", (event) => this.focus.onFocusIn(event));
  }

  private onWheel(event: CrDomEventLike): void {
    this.detachedSweep.sweep();
    if (this.pointer.wheel(event).defaultPrevented) event.preventDefault();
  }

  private onWindowMouseUp(event: CrDomEventLike): void {
    if (!this.pointer.isPressing() || this.stage.contains(event.target)) return;

    this.detachedSweep.sweep();
    this.pointer.up(event);
  }

  private onDocumentMouseDown(event: CrDomEventLike): void {
    this.keyboard.forgetContextMenuKey();
    if (!this.stage.contains(event.target)) this.focus.set(null, "pointer");
  }

  private onContextMenu(event: CrDomEventLike): void {
    const fromKey = this.keyboard.takeContextMenuKey();
    if (fromKey) {
      if (fromKey.prevented) event.preventDefault();

      return;
    }

    if (!this.stage.contains(event.target)) return;

    this.detachedSweep.sweep();
    if (this.pointer.contextMenu(event).defaultPrevented) event.preventDefault();
  }

  private onScroll(event: CrDomEventLike): void {
    this.pointer.recheckHover();
    const element = event.target;
    if (!element || element === this.stage) return;

    const node = this.engine.nodeForElement(element);
    if (node && this.engine.isAttached(node)) {
      this.send(node, scrollWire(element.scrollLeft ?? 0, element.scrollTop ?? 0));
    }
  }

  private forget(node: CrWebNode): void {
    this.pointer.forget(node);
    this.focus.forget(node);
    this.keyboard.forget(node);
  }

  private send(node: CrWebNode, wire: CrWireEvent): CrVerdict {
    wire.path = ancestryOf(node).map((pathNode) => pathNode.handle);

    return this.deliver(node, wire);
  }

  private deliver(node: CrWebNode, wire: CrWireEvent): CrVerdict {
    return deliverToSubscribers(this.subscribers, node, wire);
  }
}
