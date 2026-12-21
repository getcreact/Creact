import type {CrCursorState} from "../../native-api/types.js";
import type {CrWebNode} from "../engine/types.js";
import type {CrClientPoint, CrDomElement, CrDomEventLike} from "../types.js";
import {DOUBLE_CLICK_DETAIL, PRIMARY_BUTTON, SECONDARY_BUTTON, buttonBit, clickType} from "./buttons.js";
import {NO_BUTTON, NO_VERDICT, modifiersOf, timeOf} from "./event-json.js";
import {HoverTracker} from "./hover.js";
import {ancestryOf, isDisabled, pathUntil, sharedAncestor} from "./paths.js";
import {PointerSender} from "./pointer-sender.js";
import type {CrPointerHost, CrPointerSample, CrVerdict} from "./types.js";
import wheelDeltas from "./wheel.js";

const ORIGIN: CrClientPoint = {clientX: 0, clientY: 0};

export class PointerTracker {
  readonly sender: PointerSender;

  private readonly hover: HoverTracker;

  private active: CrWebNode | null = null;

  private cursor = {visible: false, x: 0, y: 0};

  private lastPoint: CrClientPoint | null = null;

  private lastModifiers = 0;

  private heldButtons = 0;

  constructor(private readonly host: CrPointerHost) {
    this.sender = new PointerSender(host);
    this.hover = new HoverTracker(host.engine, this.sender);
  }

  cursorState(): CrCursorState {
    return {...this.cursor, hovered: this.hover.isHovering()};
  }

  forget(node: CrWebNode): void {
    this.sender.forget(node);
    this.hover.forget(node);
    if (this.active === node) this.active = null;
  }

  sweepDetached(): void {
    this.hover.dropDetached(this.restingSample(this.lastPoint ?? ORIGIN));
    if (this.active && !this.host.engine.isAttached(this.active)) this.active = null;

    if (this.hover.isStale()) this.recheckHover();
  }

  notePointer(event: CrDomEventLike): void {
    this.sender.identify(event);
  }

  move(event: CrDomEventLike): void {
    const sample = this.sample(event, NO_BUTTON);
    this.lastPoint = {clientX: event.clientX, clientY: event.clientY};
    this.cursor = {visible: true, ...this.sender.stagePoint(event)};
    this.hover.moveTo(this.hit(event.target), sample);

    const hovered = this.hover.hoveredLeaf();
    const hoveredLive = hovered !== null && this.isAlive(hovered);
    if (hoveredLive) this.sender.send(hovered, "pointerMove", sample, {path: ancestryOf(hovered)});

    const active = this.active;
    const hoveredPath = this.hover.hoveredPath();
    if (active && this.isAlive(active) && !hoveredPath.includes(active)) {
      this.sender.send(active, "pointerMove", sample, {
        path: pathUntil(active, hoveredPath),
        extra: hoveredLive ? {echo: true} : undefined,
      });
    }
  }

  leave(event: CrDomEventLike): void {
    const sample = this.sample(event, NO_BUTTON);
    this.cursor = {...this.cursor, visible: false};
    this.lastPoint = null;
    this.hover.moveTo(null, sample);
  }

  down(event: CrDomEventLike): void {
    this.heldButtons |= buttonBit(event.button);
    const sample = this.sample(event);
    const hit = this.hit(event.target);
    this.hover.moveTo(hit, sample);
    if (!hit || !this.isAlive(hit)) return;

    this.active = hit;
    const focusChangesBefore = this.host.focusChangeCount();
    const verdict = this.sender.send(hit, "pointerDown", sample, {path: ancestryOf(hit)});
    if (verdict.defaultPrevented || hit.type !== "textinput") event.preventDefault();

    if (verdict.defaultPrevented || !this.isAlive(hit)) return;

    if (this.host.focusChangeCount() === focusChangesBefore) this.host.focusFromPointer(hit);
  }

  up(event: CrDomEventLike): void {
    this.heldButtons &= ~buttonBit(event.button);
    const sample = this.sample(event);
    const hit = this.hit(event.target);
    const pressed = this.active;
    const upTarget = pressed ?? hit;
    if (upTarget && this.isAlive(upTarget)) {
      this.sender.send(upTarget, "pointerUp", sample, {path: ancestryOf(upTarget)});
    }

    const clickTarget = this.clickTargetFor(pressed, hit);
    if (clickTarget) this.click(clickTarget, sample);

    this.active = null;
    if (this.sender.pointerType === "touch") this.endTouchHover(sample);
  }

  cancel(event: CrDomEventLike): void {
    const active = this.active;
    this.active = null;
    this.heldButtons = 0;
    if (!active || !this.isAlive(active)) return;

    const point = typeof event.clientX === "number" ? event : (this.lastPoint ?? ORIGIN);
    const sample = {...this.sample(event, NO_BUTTON), clientX: point.clientX, clientY: point.clientY};
    this.sender.send(active, "pointerCancel", sample, {path: ancestryOf(active)});
  }

  wheel(event: CrDomEventLike): CrVerdict {
    const hit = this.hit(event.target);
    if (!hit || !this.isAlive(hit)) return NO_VERDICT;

    const extra = wheelDeltas(event, this.host.window);

    return this.sender.send(hit, "wheel", this.sample(event, NO_BUTTON), {path: ancestryOf(hit), extra});
  }

  contextMenu(event: CrDomEventLike): CrVerdict {
    const hit = this.hit(event.target);
    if (!hit || !this.isAlive(hit)) return NO_VERDICT;

    const sample = this.sample(event, typeof event.button === "number" ? event.button : SECONDARY_BUTTON);

    return this.sender.send(hit, "contextMenu", {...sample, detail: Math.max(1, sample.detail)}, {path: ancestryOf(hit)});
  }

  isPressing(): boolean {
    return this.active !== null;
  }

  invalidateHover(): void {
    this.hover.invalidate();
  }

  recheckHover(): void {
    this.hover.markFresh();
    if (!this.lastPoint) return;

    const {clientX, clientY} = this.lastPoint;
    const element = this.host.document.elementFromPoint(clientX, clientY);
    this.hover.moveTo(this.hit(element), this.restingSample(this.lastPoint));
  }

  private clickTargetFor(pressed: CrWebNode | null, hit: CrWebNode | null): CrWebNode | null {
    if (!pressed || !hit || !this.isAlive(pressed) || !this.isAlive(hit)) return null;

    return sharedAncestor(pressed, hit);
  }

  private click(hit: CrWebNode, sample: CrPointerSample): void {
    if (!this.isAlive(hit) || isDisabled(hit)) return;

    this.sender.send(hit, clickType(sample.button), sample, {path: ancestryOf(hit)});
    if (sample.button !== PRIMARY_BUTTON || sample.detail !== DOUBLE_CLICK_DETAIL) return;

    if (this.isAlive(hit)) this.sender.send(hit, "doubleClick", sample, {path: ancestryOf(hit)});
  }

  private endTouchHover(sample: CrPointerSample): void {
    this.sender.resetToMouse();
    this.lastPoint = null;
    this.hover.moveTo(null, sample);
  }

  private isAlive(node: CrWebNode): boolean {
    return this.host.engine.isAlive(node);
  }

  private hit(element: CrDomElement | null): CrWebNode | null {
    return this.host.engine.nodeForElement(element);
  }

  private sample(event: CrDomEventLike, button = typeof event.button === "number" ? event.button : NO_BUTTON): CrPointerSample {
    this.lastModifiers = modifiersOf(event);

    return {
      clientX: event.clientX,
      clientY: event.clientY,
      button,
      buttons: typeof event.buttons === "number" ? event.buttons : this.heldButtons,
      detail: typeof event.detail === "number" ? event.detail : 0,
      mods: this.lastModifiers,
      t: timeOf(event),
    };
  }

  private restingSample(point: CrClientPoint): CrPointerSample {
    return {
      clientX: point.clientX,
      clientY: point.clientY,
      button: NO_BUTTON,
      buttons: this.heldButtons,
      detail: 0,
      mods: this.lastModifiers,
      t: undefined,
    };
  }
}
