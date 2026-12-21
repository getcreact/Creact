import type {CrWebNode} from "../engine/types.js";
import type {CrDomDocument, CrDomElement, CrDomEventLike, CrDomEventTarget, CrDomListener} from "../types.js";
import {changeWire, compositionUpdateWire, selectWire, textWire} from "./event-json.js";
import type {CrWireEvent} from "../../reconciler/event-types.js";
import type {CrSelectionRange, CrVerdict} from "./types.js";

interface CrTextHost {
  readonly stage: CrDomElement;
  readonly document: CrDomDocument;

  listen(target: CrDomEventTarget, type: string, handler: CrDomListener): void;

  target(): CrWebNode | null;

  send(node: CrWebNode, wire: CrWireEvent): CrVerdict;
}

const COMPOSITION_INPUT_TYPES: ReadonlySet<string> = new Set(["insertCompositionText", "insertFromComposition", "deleteCompositionText"]);

function selectionOf(element: CrDomElement): CrSelectionRange {
  const length = element.value.length;
  const anchor = element.selectionStart ?? length;
  const focus = element.selectionEnd ?? anchor;

  return {start: Math.min(anchor, focus), end: Math.max(anchor, focus)};
}

function sameSelection(reported: CrSelectionRange | undefined, current: CrSelectionRange): boolean {
  return reported !== undefined && reported.start === current.start && reported.end === current.end;
}

function selectedText(element: CrDomElement): string {
  const {start, end} = selectionOf(element);

  return element.value.slice(start, end);
}

function insertedText(event: CrDomEventLike): string {
  if (typeof event.data === "string" && event.data.length > 0) return event.data;

  return event.dataTransfer?.getData("text/plain") ?? "";
}

export class NativeTextBridge {
  private readonly reportedSelection = new WeakMap<CrWebNode, CrSelectionRange>();

  constructor(private readonly host: CrTextHost) {
    const {stage} = host;
    host.listen(stage, "beforeinput", (event) => this.onBeforeInput(event));
    host.listen(stage, "input", () => this.onInput());
    host.listen(host.document, "selectionchange", () => this.onSelectionChange());
    host.listen(stage, "compositionstart", (event) => this.sendToTarget(textWire("compositionStart", event.data ?? "")));
    host.listen(stage, "compositionupdate", (event) => this.sendToTarget(compositionUpdateWire(event.data ?? "")));
    host.listen(stage, "compositionend", (event) => this.onCompositionEnd(event));
    host.listen(stage, "copy", (event) => this.onClipboard("copy", event));
    host.listen(stage, "cut", (event) => this.onClipboard("cut", event));
    host.listen(stage, "paste", (event) => this.onClipboard("paste", event));
  }

  private onBeforeInput(event: CrDomEventLike): void {
    const target = this.host.target();
    if (!target) {
      event.preventDefault();

      return;
    }

    if (COMPOSITION_INPUT_TYPES.has(event.inputType)) return;

    const text = insertedText(event);
    if (text.length > 0 && this.prevented(target, textWire("textInput", text))) event.preventDefault();
  }

  private onInput(): void {
    const target = this.host.target();
    if (!target) return;

    const selection = selectionOf(target.element);
    this.reportedSelection.set(target, selection);
    this.host.send(target, changeWire(target.element.value, selection));
  }

  private onSelectionChange(): void {
    const target = this.host.target();
    if (!target) return;

    const selection = selectionOf(target.element);
    if (sameSelection(this.reportedSelection.get(target), selection)) return;

    this.reportedSelection.set(target, selection);
    this.host.send(target, selectWire(selection));
  }

  private onCompositionEnd(event: CrDomEventLike): void {
    const target = this.host.target();
    if (!target) return;

    this.host.send(target, textWire("compositionEnd", event.data ?? ""));
    if (event.data) this.host.send(target, textWire("textInput", event.data));
  }

  private onClipboard(type: "copy" | "cut" | "paste", event: CrDomEventLike): void {
    const target = this.host.target();
    if (!target) return;

    const text = type === "paste" ? (event.clipboardData?.getData("text/plain") ?? "") : selectedText(target.element);
    if (this.prevented(target, textWire(type, text))) event.preventDefault();
  }

  private sendToTarget(wire: CrWireEvent): void {
    const target = this.host.target();
    if (target) this.host.send(target, wire);
  }

  private prevented(target: CrWebNode, wire: CrWireEvent): boolean {
    return this.host.send(target, wire).defaultPrevented;
  }
}
