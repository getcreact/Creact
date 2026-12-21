import type {CrInstance} from "../../reconciler/instance-types.js";
import type {CrElement} from "../element.js";
import type {CrDOMRect} from "../geometry.js";
import type {CrIntersectionObserver} from "./intersection-observer.js";
import type {CrResizeObserver} from "./resize-observer.js";

export interface CrLayoutClient {
  check(): void;

  forget(node: CrInstance): void;
}

export interface CrResizeObserverSize {
  readonly inlineSize: number;
  readonly blockSize: number;
}

export interface CrResizeObserverEntry {
  readonly target: CrElement;
  readonly contentRect: CrDOMRect;
  readonly borderBoxSize: readonly CrResizeObserverSize[];
  readonly contentBoxSize: readonly CrResizeObserverSize[];
  readonly devicePixelContentBoxSize: readonly CrResizeObserverSize[];
}

export type CrResizeObserverCallback = (entries: CrResizeObserverEntry[], observer: CrResizeObserver) => void;

export interface CrIntersectionObserverInit {
  root?: unknown;
  rootMargin?: string;
  threshold?: number | readonly number[];
}

export interface CrIntersectionObserverEntry {
  readonly time: number;
  readonly target: CrElement;
  readonly rootBounds: CrDOMRect | null;
  readonly boundingClientRect: CrDOMRect;
  readonly intersectionRect: CrDOMRect;
  readonly intersectionRatio: number;
  readonly isIntersecting: boolean;
}

export type CrIntersectionObserverCallback = (entries: CrIntersectionObserverEntry[], observer: CrIntersectionObserver) => void;

export type Margin = readonly [value: number, unit: string];

export type Margins = readonly [top: Margin, right: Margin, bottom: Margin, left: Margin];
