/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import {type CrLooseEvent, keyDown, mountWithIds, pointer, send} from "./support/dom-event-dispatch.js";
import {installJsonHostPerTest} from "./support/json-host.js";

installJsonHostPerTest();

type CrModifierEvent = Record<string, unknown> & {getModifierState(key: string): boolean};

type CrRecordedPointerEvent = CrModifierEvent & {isPropagationStopped(): boolean};

async function pointerDownEvents(...extras: Record<string, unknown>[]): Promise<CrRecordedPointerEvent[]> {
  const events: CrRecordedPointerEvent[] = [];
  const handle = await mountWithIds(<box id="a" onPointerDown={(e: CrLooseEvent) => events.push(e as unknown as CrRecordedPointerEvent)} />);
  for (const extra of extras) send(handle("a"), pointer("pointerDown", [handle("a")], extra));

  return events;
}

describe("the synthetic pointer event", () => {
  let event: CrRecordedPointerEvent;

  beforeEach(async () => {
    const [first] = await pointerDownEvents({localX: 5, localY: 6, mods: 3});
    if (!first) throw new Error("pointerDown did not reach the handler");
    event = first;
  });

  test("has the DOM's lower-case type", () => {
    expect(event.type).toBe("pointerdown");
  });

  test("carries the position as client, page, screen and x/y coordinates", () => {
    expect([event.clientX, event.clientY, event.pageX, event.pageY, event.screenX, event.screenY, event.x, event.y]).toEqual([12, 34, 12, 34, 12, 34, 12, 34]);
  });

  test("carries the local position as offsetX and offsetY", () => {
    expect([event.offsetX, event.offsetY]).toEqual([5, 6]);
  });

  test("carries the button, buttons, detail and pointer fields", () => {
    expect([event.button, event.buttons, event.detail, event.pointerId, event.pointerType, event.pressure]).toEqual([0, 1, 1, 0, "mouse", 0.5]);
  });

  test("carries the modifiers under DOM and the old creact names", () => {
    expect([event.ctrlKey, event.shiftKey, event.altKey, event.metaKey, event.ctrl, event.shift]).toEqual([true, true, false, false, true, true]);
  });

  test("getModifierState reads the held modifiers", () => {
    expect([event.getModifierState("Control"), event.getModifierState("Alt")]).toEqual([true, false]);
  });

  test("carries the host time as timeStamp", () => {
    expect(event.timeStamp).toBe(1234.5);
  });

  test("the mouse pointer is primary", () => {
    expect(event.isPrimary).toBe(true);
  });

  test("propagation is not stopped by default", () => {
    expect(event.isPropagationStopped()).toBe(false);
  });

  test("nativeEvent is the host event", () => {
    expect((event.nativeEvent as {type: string}).type).toBe("pointerDown");
  });

  test("the host's path is not exposed", () => {
    expect(event.path).toBeUndefined();
  });
});

describe("getModifierState", () => {
  test("is shared between events", async () => {
    const [first, second] = await pointerDownEvents({mods: 16}, {mods: 65});

    expect(first?.getModifierState).toBe(second?.getModifierState);
  });

  test("reads each event's own modifiers", async () => {
    const [first, second] = await pointerDownEvents({mods: 16}, {mods: 65});

    expect([first?.getModifierState("CapsLock"), first?.getModifierState("Shift")]).toEqual([true, false]);
    expect([second?.getModifierState("CapsLock"), second?.getModifierState("Shift"), second?.getModifierState("AltGraph")]).toEqual([false, true, true]);
  });

  test("leaves no raw mods field on the event", async () => {
    const [first] = await pointerDownEvents({mods: 16});

    expect(Object.keys(first ?? {})).not.toContain("mods");
  });
});

describe("the synthetic key event", () => {
  test("carries the W3C key, the legacy names, location and keyCode", async () => {
    const events: Record<string, unknown>[] = [];
    const handle = await mountWithIds(<box id="a" onKeyDown={(e: CrLooseEvent) => events.push(e as unknown as Record<string, unknown>)} />);
    send(handle("a"), keyDown("Enter", [handle("a")], {code: "NumpadEnter", legacyKey: "Keypad Enter", legacyCode: "Keypad Enter"}));

    const [e] = events;
    expect([e?.type, e?.key, e?.code, e?.legacyKey, e?.location, e?.keyCode, e?.which]).toEqual(["keydown", "Enter", "NumpadEnter", "Keypad Enter", 3, 13, 13]);
  });
});

describe("the synthetic focus event", () => {
  test("bubbles like React's, with relatedTarget and cause", async () => {
    const log: unknown[] = [];
    const handle = await mountWithIds(
      <box id="outer" onFocus={(e: CrLooseEvent) => log.push(["outer", e.type, Number(e.relatedTarget), e.cause])}>
        <box id="inner" tabIndex={0} />
        <box id="other" tabIndex={0} />
      </box>,
    );
    send(handle("inner"), {type: "focus", cause: "keyboard", relatedTarget: handle("other"), path: [handle("inner"), handle("outer")]});

    expect(log).toEqual([["outer", "focus", handle("other"), "keyboard"]]);
  });
});
