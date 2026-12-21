import {DiscreteEventPriority} from "react-reconciler/constants.js";
import {noteEventListener} from "../reconciler/event-interest.js";
import {runWithEventPriority} from "../reconciler/event-priority.js";
import {inputVerdict} from "../reconciler/input-verdict.js";
import type {CrWireEvent} from "../reconciler/event-types.js";
import {CrSyntheticEvent} from "../reconciler/synthetic-event.js";
import {parseWireEvent, stringField} from "../reconciler/wire-event.js";
import {watchSignal} from "./abort-algorithm.js";
import {routesElements} from "./element-routing.js";
import {callListener, optionsObject} from "./listener-callback.js";
import {type CrAddListenerOptions, type CrListener, type CrMutableGlobal, WindowPhase} from "./types.js";

export type CrWindowCallback = CrListener | {handleEvent(event: unknown): void};

interface CrWindowListener {
  readonly callback: CrWindowCallback;
  readonly capture: boolean;
  readonly once: boolean;
  removed: boolean;
}

type CrHostInput = NonNullable<CrMutableGlobal["__cr_input"]>;

interface CrWindowInputBinding {
  readonly input: CrHostInput;
  readonly token: number;
}

const KEY_EVENT_TYPES: ReadonlyMap<string, string> = new Map([
  ["keyDown", "keydown"],
  ["keyUp", "keyup"],
]);

const HOST_FED_TYPES: ReadonlySet<string> = new Set(["keydown", "keyup", "resize", "focus", "blur", "visibilitychange", "orientationchange"]);

function isCapture(options: CrAddListenerOptions | undefined): boolean {
  return options === true || optionsObject(options).capture === true;
}

function runsInPhase(listener: CrWindowListener, phase: WindowPhase): boolean {
  return phase === WindowPhase.Target || listener.capture === (phase === WindowPhase.Capture);
}

function captureFirst(listeners: readonly CrWindowListener[]): CrWindowListener[] {
  return [...listeners.filter((listener) => listener.capture), ...listeners.filter((listener) => !listener.capture)];
}

function stoppedImmediately(event: unknown): boolean {
  const check = (event as {isImmediatePropagationStopped?: () => boolean}).isImmediatePropagationStopped;

  return typeof check === "function" && check.call(event);
}

export function currentWindow(): unknown {
  return (globalThis as {window?: unknown}).window ?? null;
}

function windowEvent(type: string, wire: CrWireEvent): CrSyntheticEvent {
  const win = currentWindow();
  const event = new CrSyntheticEvent({type, bubbles: false, cancelable: true}, wire, win);
  event.key = stringField(wire.key, "");
  event.code = stringField(wire.code, "");
  event.currentTarget = win;

  return event;
}

export class WindowListenerRegistry {
  private readonly byType = new Map<string, CrWindowListener[]>();

  private inputBinding: CrWindowInputBinding | null = null;

  hidden = false;

  private tracksVisibility = false;

  constructor(private readonly globals: CrMutableGlobal) {}

  add(type: string, callback: CrWindowCallback, options?: CrAddListenerOptions): void {
    const signal = optionsObject(options).signal as {aborted?: boolean} | null | undefined;
    if (signal?.aborted) return;

    const capture = isCapture(options);
    if (this.find(type, callback, capture)) return;

    const listener: CrWindowListener = {callback, capture, once: optionsObject(options).once === true, removed: false};
    const listeners = this.byType.get(type);
    if (listeners) listeners.push(listener);
    else this.byType.set(type, [listener]);

    if (signal) watchSignal(signal, () => this.drop(type, listener));

    noteEventListener(type);

    if (HOST_FED_TYPES.has(type)) this.subscribeInput();
  }

  remove(type: string, callback: CrWindowCallback, options?: CrAddListenerOptions): void {
    const listener = this.find(type, callback, isCapture(options));
    if (listener) this.drop(type, listener);
  }

  trackVisibility(): void {
    this.tracksVisibility = true;
    this.subscribeInput();
  }

  has(type: string): boolean {
    return this.byType.has(type);
  }

  dispatch(type: string, event: unknown, phase: WindowPhase = WindowPhase.Target): void {
    const listeners = this.byType.get(type);
    if (!listeners) return;

    for (const listener of captureFirst(listeners)) {
      if (listener.removed || !runsInPhase(listener, phase)) continue;

      if (listener.once) this.drop(type, listener);

      this.invoke(listener.callback, event);
      if (stoppedImmediately(event)) return;
    }
  }

  private find(type: string, callback: CrWindowCallback, capture: boolean): CrWindowListener | undefined {
    return this.byType.get(type)?.find((listener) => listener.callback === callback && listener.capture === capture);
  }

  private drop(type: string, listener: CrWindowListener): void {
    listener.removed = true;
    const listeners = this.byType.get(type);
    if (!listeners) return;

    const index = listeners.indexOf(listener);
    if (index >= 0) listeners.splice(index, 1);

    if (listeners.length === 0) this.byType.delete(type);

    if (!this.tracksVisibility && !this.hasHostFedListeners()) this.unsubscribeInput();
  }

  private hasHostFedListeners(): boolean {
    for (const type of this.byType.keys()) if (HOST_FED_TYPES.has(type)) return true;

    return false;
  }

  private invoke(callback: CrWindowCallback, event: unknown): void {
    try {
      callListener(undefined, callback, event);
    } catch (error) {
      this.globals.console?.error?.("creact: window event listener threw", error);
    }
  }

  private onHostEvent(json: string): number {
    const wire = parseWireEvent(json);
    if (!wire) return 0;

    if (wire.window === true) {
      if (wire.type === "visibilitychange") this.hidden = wire.hidden === true;

      this.dispatchHostEvent(wire.type, wire);

      return 0;
    }

    const keyType = KEY_EVENT_TYPES.get(wire.type);
    if (!keyType || routesElements(this.globals.__cr_input)) return 0;

    return inputVerdict(false, this.dispatchHostEvent(keyType, wire).defaultPrevented);
  }

  private dispatchHostEvent(type: string, wire: CrWireEvent): CrSyntheticEvent {
    const event = windowEvent(type, wire);
    runWithEventPriority(DiscreteEventPriority, () => this.dispatch(type, event));

    return event;
  }

  private subscribeInput(): void {
    const input = this.globals.__cr_input;
    if (!input || typeof input.subscribe !== "function" || this.inputBinding?.input === input) return;

    this.unsubscribeInput();
    this.inputBinding = {input, token: input.subscribe((_handle: number, json: string) => this.onHostEvent(json))};
  }

  private unsubscribeInput(): void {
    this.inputBinding?.input.unsubscribe(this.inputBinding.token);
    this.inputBinding = null;
  }
}
