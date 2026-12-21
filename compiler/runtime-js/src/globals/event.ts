import {type CrEventInit, type CrEventState, EventPhase} from "./types.js";
import type {CrEventTarget} from "./event-target.js";
import {constructing, requireArgs} from "./webidl/args.js";
import {internalSlot} from "./webidl/brand.js";
import performanceNow from "./webidl/clock.js";
import {defineConstants, defineTag} from "./webidl/define.js";

const PHASE_CONSTANTS = {
  NONE: EventPhase.None,
  CAPTURING_PHASE: EventPhase.Capturing,
  AT_TARGET: EventPhase.AtTarget,
  BUBBLING_PHASE: EventPhase.Bubbling,
} as const;

const eventStates = new WeakMap<object, CrEventState>();

export function eventState(event: unknown): CrEventState | undefined {
  return eventStates.get(event as object);
}

function stateOf(event: unknown): CrEventState {
  return internalSlot(eventStates, event, "an Event");
}

function cancel(state: CrEventState): void {
  if (state.cancelable && !state.inPassive) state.canceled = true;
}

export class CrEvent {
  declare static readonly NONE: EventPhase.None;
  declare static readonly CAPTURING_PHASE: EventPhase.Capturing;
  declare static readonly AT_TARGET: EventPhase.AtTarget;
  declare static readonly BUBBLING_PHASE: EventPhase.Bubbling;

  declare readonly NONE: EventPhase.None;
  declare readonly CAPTURING_PHASE: EventPhase.Capturing;
  declare readonly AT_TARGET: EventPhase.AtTarget;
  declare readonly BUBBLING_PHASE: EventPhase.Bubbling;
  declare readonly isTrusted: boolean;

  constructor(...args: [type: string, init?: CrEventInit]) {
    requireArgs(constructing("Event"), args.length);
    const [type, init] = args;
    eventStates.set(this, {
      type: String(type),
      bubbles: Boolean(init?.bubbles),
      cancelable: Boolean(init?.cancelable),
      composed: Boolean(init?.composed),
      timeStamp: performanceNow(),
      target: null,
      currentTarget: null,
      phase: EventPhase.None,
      canceled: false,
      stop: false,
      stopImmediate: false,
      inPassive: false,
      dispatching: false,
    });
    Object.defineProperty(this, "isTrusted", {value: false, enumerable: true});
  }

  get type(): string {
    return stateOf(this).type;
  }

  get target(): CrEventTarget | null {
    return stateOf(this).target;
  }

  get srcElement(): CrEventTarget | null {
    return stateOf(this).target;
  }

  get currentTarget(): CrEventTarget | null {
    return stateOf(this).currentTarget;
  }

  get eventPhase(): EventPhase {
    return stateOf(this).phase;
  }

  get bubbles(): boolean {
    return stateOf(this).bubbles;
  }

  get cancelable(): boolean {
    return stateOf(this).cancelable;
  }

  get composed(): boolean {
    return stateOf(this).composed;
  }

  get defaultPrevented(): boolean {
    return stateOf(this).canceled;
  }

  get timeStamp(): number {
    return stateOf(this).timeStamp;
  }

  get returnValue(): boolean {
    return !stateOf(this).canceled;
  }

  set returnValue(value: boolean) {
    if (!value) cancel(stateOf(this));
  }

  get cancelBubble(): boolean {
    return stateOf(this).stop;
  }

  set cancelBubble(value: boolean) {
    if (value) stateOf(this).stop = true;
  }

  composedPath(): CrEventTarget[] {
    const state = stateOf(this);

    return state.dispatching && state.currentTarget ? [state.currentTarget] : [];
  }

  preventDefault(): void {
    cancel(stateOf(this));
  }

  stopPropagation(): void {
    stateOf(this).stop = true;
  }

  stopImmediatePropagation(): void {
    const state = stateOf(this);
    state.stop = true;
    state.stopImmediate = true;
  }

  initEvent(type: string, bubbles = false, cancelable = false): void {
    const state = stateOf(this);
    if (state.dispatching) return;

    state.type = String(type);
    state.bubbles = Boolean(bubbles);
    state.cancelable = Boolean(cancelable);
    state.stop = false;
    state.stopImmediate = false;
    state.canceled = false;
    state.target = null;
  }
}

defineTag(CrEvent.prototype, "Event");
defineConstants(CrEvent, PHASE_CONSTANTS);
defineConstants(CrEvent.prototype, PHASE_CONSTANTS);
