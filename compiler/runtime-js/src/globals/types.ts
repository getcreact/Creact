import type {CrAbortSignal} from "./abort-signal.js";
import type {CrEvent} from "./event.js";
import type {CrEventTarget} from "./event-target.js";

export type CrAnyFn = (...args: unknown[]) => unknown;

export interface CrMutableGlobal {
  console?: {
    log?: CrAnyFn;
    warn?: CrAnyFn;
    error?: CrAnyFn;
    debug?: CrAnyFn;
    info?: CrAnyFn;
  };
  setTimeout?: CrAnyFn;
  clearTimeout?: CrAnyFn;
  queueMicrotask?: CrAnyFn;
  performance?: {now?: () => number};
  Date?: {now?: () => number};
  Promise?: PromiseConstructor;
  __cr_now?: () => number;
  window?: unknown;
  document?: unknown;
  __cr_input?: {
    subscribe(cb: (handle: number, json: string) => number | undefined): number;
    unsubscribe(token: number): void;
  };
}

export type CrListener = (event: unknown) => void;
export type CrAddListenerOptions = boolean | {capture?: boolean; once?: boolean; signal?: unknown};

export enum WindowPhase {
  Capture,
  Bubble,
  Target,
}

export enum EventPhase {
  None = 0,
  Capturing = 1,
  AtTarget = 2,
  Bubbling = 3,
}

export interface CrEventInit {
  bubbles?: boolean;
  cancelable?: boolean;
  composed?: boolean;
}

export type CrEventCallback = ((event: CrEvent) => unknown) | {handleEvent(event: CrEvent): unknown};

export interface CrListenerOptions {
  capture?: boolean;
  once?: boolean;
  passive?: boolean;
  signal?: unknown;
}

export interface CrEventState {
  type: string;
  bubbles: boolean;
  cancelable: boolean;
  readonly composed: boolean;
  readonly timeStamp: number;
  target: CrEventTarget | null;
  currentTarget: CrEventTarget | null;
  phase: EventPhase;
  canceled: boolean;
  stop: boolean;
  stopImmediate: boolean;
  inPassive: boolean;
  dispatching: boolean;
}

export interface CrWeakReference<T> {
  deref(): T | undefined;
}

export interface CrSignalState {
  aborted: boolean;
  reason: unknown;
  readonly algorithms: Set<() => void>;
  dependent: boolean;
  readonly sources: CrAbortSignal[];
  readonly foreignSources: object[];
  readonly dependents: Set<CrWeakReference<CrAbortSignal>>;
  readonly observedDependents: Set<CrAbortSignal>;
}
