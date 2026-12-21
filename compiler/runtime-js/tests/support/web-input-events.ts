import {InputVerdict} from "../../src/reconciler/event-types.js";
import {type makeHarness, sentOf} from "./web-input-harness.js";

export type WebInputHarness = Awaited<ReturnType<typeof makeHarness>>;

type WebInputEvent = WebInputHarness["events"][number]["event"];

export interface DomDefaultCounter {
  count: number;
  preventDefault: () => void;
}

export function rootHandleOf(h: WebInputHarness): number {
  const root = h.engine.root();
  if (!root) throw new Error("the web engine has no root");

  return root.handle;
}

export function firstSent(h: WebInputHarness, type: string): WebInputEvent {
  const sent = sentOf(h, type)[0];
  if (!sent) throw new Error(`no ${type} event was sent`);

  return sent.event;
}

export function lastSent(h: WebInputHarness, type: string): WebInputEvent {
  const sent = sentOf(h, type).at(-1);
  if (!sent) throw new Error(`no ${type} event was sent`);

  return sent.event;
}

export function handlesOf(h: WebInputHarness, type: string): number[] {
  return sentOf(h, type).map((sent) => sent.handle);
}

export function preventDefaultOn(h: WebInputHarness, type: string): void {
  h.input.subscribe((_handle, json) => (JSON.parse(json).type === type ? InputVerdict.DefaultPrevented : 0));
}

export function domDefaultCounter(): DomDefaultCounter {
  const counter = {
    count: 0,
    preventDefault: () => {
      counter.count++;
    },
  };

  return counter;
}
