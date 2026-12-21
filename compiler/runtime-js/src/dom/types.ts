import type {CrAttrTest, CrContextCondition, CrPseudoTest, CrRelativeTest} from "../reconciler/style/types.js";
import type {DOCUMENT_KEY} from "./listener-registry.js";
import type {CrDomNode} from "./tree.js";

export type CrDomListener = ((event: CrDomEvent) => void) | {handleEvent(event: CrDomEvent): void};

export type CrDomListenerOptions =
  | boolean
  | {
      readonly capture?: boolean;
      readonly once?: boolean;
      readonly passive?: boolean;
      readonly signal?: unknown;
    };

export interface CrDomEvent extends Record<string, unknown> {
  type: string;
  target: unknown;
  currentTarget: unknown;
  eventPhase: number;
  bubbles: boolean;
  cancelable: boolean;
  defaultPrevented: boolean;
  isTrusted: boolean;
  timeStamp: number;
  preventDefault(): void;
  stopPropagation(): void;
  stopImmediatePropagation(): void;
  composedPath(): unknown[];
}

export interface CrFocusOptions {
  readonly preventScroll?: boolean;
  readonly focusVisible?: boolean;
}

export interface CrDispatchedEvent {
  readonly type: string;
  readonly bubbles?: boolean;
}

export type CrListenerKey = CrDomNode | typeof DOCUMENT_KEY;

export interface CrListenerEntry {
  readonly listener: CrDomListener;
  readonly capture: boolean;
  readonly once: boolean;
  readonly passive: boolean;
}

export interface CrPropagationState {
  stopped: boolean;
  immediate: boolean;
}

export type CrCombinator = "descendant" | "child" | "next" | "sibling";

export interface CrSelectorCompound {
  readonly classes: string[];
  tag?: string;
  readonly states: string[];
  readonly attrs: CrAttrTest[];
  readonly pseudo: CrPseudoTest[];
  readonly not: CrContextCondition[];
  readonly any: CrContextCondition[][];
  readonly has: CrRelativeTest[];
  root: boolean;
  scope: boolean;
  never: boolean;
}

export interface CrSelectorComplex {
  readonly compounds: CrSelectorCompound[];
  readonly combinators: CrCombinator[];
}
