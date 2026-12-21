import type {CrWireEvent} from "../../reconciler/event-types.js";
import type {WebEngine} from "../engine/engine.js";
import type {CrWebNode} from "../engine/types.js";
import type {CrClientPoint, CrDomDocument, CrDomElement, CrDomWindow} from "../types.js";

export interface CrVerdict {
  readonly stopped: boolean;
  readonly defaultPrevented: boolean;
}

export interface CrSelectionRange {
  readonly start: number;
  readonly end: number;
}

export type CrDeliver = (node: CrWebNode, wire: CrWireEvent) => CrVerdict;

export interface CrPointerHost {
  readonly engine: WebEngine;
  readonly stage: CrDomElement;
  readonly document: CrDomDocument;
  readonly window: CrDomWindow;

  scale(): number;

  deliver: CrDeliver;

  focusFromPointer(hit: CrWebNode): void;

  focusChangeCount(): number;
}

export interface CrPointerSample extends CrClientPoint {
  readonly button: number;
  readonly buttons: number;
  readonly detail: number;
  readonly mods: number;
  readonly t: number | undefined;
}

export interface CrSendOptions {
  readonly path?: readonly CrWebNode[];
  readonly extra?: Readonly<Record<string, unknown>>;
}
