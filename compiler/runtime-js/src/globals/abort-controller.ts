import {CrAbortSignal, createSignal} from "./abort-signal.js";
import {abortSignal} from "./abort-signal-state.js";
import {internalSlot} from "./webidl/brand.js";
import {defineTag} from "./webidl/define.js";

const controllerSignals = new WeakMap<object, CrAbortSignal>();

export class CrAbortController {
  constructor() {
    controllerSignals.set(this, createSignal());
  }

  get signal(): CrAbortSignal {
    return internalSlot(controllerSignals, this, "an AbortController");
  }

  abort(reason?: unknown): void {
    abortSignal(this.signal, reason);
  }
}

defineTag(CrAbortController.prototype, "AbortController");

export function installAbort(globals: object): void {
  const target = globals as {AbortController?: unknown; AbortSignal?: unknown};
  if (typeof target.AbortController === "function" && typeof target.AbortSignal === "function") return;

  target.AbortController = CrAbortController;
  target.AbortSignal = CrAbortSignal;
}
