import {CrEvent} from "./event.js";
import type {CrEventInit} from "./types.js";
import {defineTag} from "./webidl/define.js";

interface CrCustomEventInit extends CrEventInit {
  detail?: unknown;
}

const details = new WeakMap<object, unknown>();

export class CrCustomEvent extends CrEvent {
  constructor(...args: [type: string, init?: CrCustomEventInit]) {
    super(...args);
    details.set(this, args[1]?.detail ?? null);
  }

  get detail(): unknown {
    return details.get(this) ?? null;
  }
}

defineTag(CrCustomEvent.prototype, "CustomEvent");
