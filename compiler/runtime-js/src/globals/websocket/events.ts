import {CrEvent} from "../event.js";
import type {CrEventInit} from "../types.js";
import {constructing, requireArgs} from "../webidl/args.js";
import {defineReadonly, defineTag} from "../webidl/define.js";

interface CrMessageEventInit extends CrEventInit {
  readonly data?: unknown;
  readonly origin?: string;
  readonly lastEventId?: string;
}

interface CrCloseEventInit extends CrEventInit {
  readonly code?: number;
  readonly reason?: string;
  readonly wasClean?: boolean;
}

export class CrMessageEvent extends CrEvent {
  declare readonly data: unknown;
  declare readonly origin: string;
  declare readonly lastEventId: string;
  declare readonly source: null;
  declare readonly ports: readonly unknown[];

  constructor(...args: [type: string, init?: CrMessageEventInit]) {
    requireArgs(constructing("MessageEvent"), args.length);
    const [type, init] = args;
    super(type, init);
    defineReadonly(this, {
      data: init?.data ?? null,
      origin: String(init?.origin ?? ""),
      lastEventId: String(init?.lastEventId ?? ""),
      source: null,
      ports: Object.freeze([]),
    });
  }
}

defineTag(CrMessageEvent.prototype, "MessageEvent");

export class CrCloseEvent extends CrEvent {
  declare readonly code: number;
  declare readonly reason: string;
  declare readonly wasClean: boolean;

  constructor(...args: [type: string, init?: CrCloseEventInit]) {
    requireArgs(constructing("CloseEvent"), args.length);
    const [type, init] = args;
    super(type, init);
    defineReadonly(this, {
      code: Number(init?.code ?? 0) & 0xffff,
      reason: String(init?.reason ?? ""),
      wasClean: Boolean(init?.wasClean),
    });
  }
}

defineTag(CrCloseEvent.prototype, "CloseEvent");
