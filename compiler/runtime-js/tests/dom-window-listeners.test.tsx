/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {installEventListenerShim} from "../src/globals/event-listeners.js";
import type {CrMutableGlobal} from "../src/globals/types.js";
import {InputVerdict} from "../src/reconciler/event-types.js";
import {type CrLooseEvent, keyDown, mountWithIds, pointer, send} from "./support/dom-event-dispatch.js";
import {hostGlobals} from "./support/globals.js";
import {input, installJsonHostPerTest} from "./support/json-host.js";

installJsonHostPerTest();

interface CrShimWindow {
  addEventListener(type: string, listener: (e: CrLooseEvent) => void, capture?: boolean): void;
}

interface CrShimDocument {
  hidden: boolean;
  visibilityState: string;
}

function shimmedGlobal(): CrMutableGlobal {
  const g = {window: {}, __cr_input: input} as unknown as CrMutableGlobal;
  installEventListenerShim(g);

  return g;
}

function shimmedWindow(): CrShimWindow {
  return shimmedGlobal().window as CrShimWindow;
}

describe("window listeners and element events", () => {
  test("a key event that bubbles past the root reaches window listeners after element handlers", async () => {
    const log: string[] = [];
    shimmedWindow().addEventListener("keydown", (e) => log.push(`window:${e.key}`));
    const handle = await mountWithIds(<box id="a" onKeyDown={() => log.push("element")} />);
    send(handle("a"), keyDown("Escape", [handle("a")]));

    expect(log).toEqual(["element", "window:Escape"]);
  });

  test("a pointer move reaches window listeners, but its echo does not", async () => {
    const log: string[] = [];
    shimmedWindow().addEventListener("pointermove", () => log.push("window:move"));
    const handle = await mountWithIds(<box id="a" />);
    send(handle("a"), pointer("pointerMove", [handle("a")]));
    send(handle("a"), pointer("pointerMove", [handle("a")], {echo: true}));

    expect(log).toEqual(["window:move"]);
  });

  describe("a capturing window listener", () => {
    async function keyLog(key: string): Promise<string[]> {
      const log: string[] = [];
      const win = shimmedWindow();
      win.addEventListener("keydown", (e) => log.push(`bubble:${e.key}`));
      win.addEventListener(
        "keydown",
        (e) => {
          log.push(`capture:${e.key}`);
          if (e.key === "Escape") e.stopPropagation();
        },
        true,
      );
      const handle = await mountWithIds(<box id="a" onKeyDown={(e: CrLooseEvent) => log.push(`element:${e.key}`)} />);
      send(handle("a"), keyDown(key, [handle("a")]));

      return log;
    }

    test("runs before element handlers", async () => {
      expect(await keyLog("a")).toEqual(["capture:a", "element:a", "bubble:a"]);
    });

    test("can stop the event from reaching element handlers", async () => {
      expect(await keyLog("Escape")).toEqual(["capture:Escape"]);
    });
  });

  describe("a window listener that prevents the default", () => {
    let windowHeard: number;
    let handle: (id: string) => number;

    beforeEach(async () => {
      windowHeard = 0;
      shimmedWindow().addEventListener("keydown", (e) => {
        windowHeard++;
        e.preventDefault();
      });
      handle = await mountWithIds(<box id="a" onKeyDown={(e: CrLooseEvent) => e.key === "x" && e.stopPropagation()} />);
    });

    test("reports the event to the host as default-prevented", () => {
      expect(send(handle("a"), keyDown("Tab", [handle("a")]))).toBe(InputVerdict.DefaultPrevented);
    });

    test("does not hear an event an element stopped", () => {
      send(handle("a"), keyDown("x", [handle("a")]));

      expect(windowHeard).toBe(0);
    });
  });
});

describe("window events from the host", () => {
  test("resize, focus, blur and visibilitychange reach window listeners", async () => {
    const win = shimmedWindow();
    await mountWithIds(<box id="a" />);
    const log: string[] = [];
    for (const type of ["resize", "focus", "blur", "visibilitychange", "orientationchange"]) {
      win.addEventListener(type, (e) => log.push(`${e.type}${type === "resize" ? `:${e.width}` : ""}`));
    }
    send(1, {type: "resize", window: true, width: 640, height: 480});
    send(1, {type: "blur", window: true});
    send(1, {type: "focus", window: true});
    send(1, {type: "visibilitychange", window: true, hidden: true});

    expect(log).toEqual(["resize:640", "blur", "focus", "visibilitychange"]);
  });

  test("a host visibilitychange heard by a window listener updates document.hidden and visibilityState", async () => {
    const g = shimmedGlobal();
    await mountWithIds(<box id="a" />);
    (g.window as CrShimWindow).addEventListener("visibilitychange", () => {});
    const doc = g.document as CrShimDocument;
    send(1, {type: "visibilitychange", window: true, hidden: true});
    expect([doc.hidden, doc.visibilityState]).toEqual([true, "hidden"]);

    send(1, {type: "visibilitychange", window: true, hidden: false});
    expect(doc.hidden).toBe(false);
  });

  describe("with a window that starts hidden", () => {
    let originalNative: unknown;

    beforeEach(() => {
      originalNative = hostGlobals.__cr_native;
      hostGlobals.__cr_native = {...(originalNative as object), getWindowState: () => ({focused: false, hidden: true})};
    });

    afterEach(() => {
      hostGlobals.__cr_native = originalNative;
    });

    test("document.hidden reads the engine's window state", () => {
      const doc = shimmedGlobal().document as CrShimDocument;

      expect([doc.hidden, doc.visibilityState]).toEqual([true, "hidden"]);
    });
  });
});
