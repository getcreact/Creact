import {describe, expect, test} from "bun:test";

import type {CrNodeHandle, CrQuad} from "../src/reconciler/types.js";
import type {CrPointerButtonEvent} from "../src/reconciler/event-types.js";
import {getContentHeight, getContentWidth, getMaxScroll, getMaxScrollX, getScrollX, getScrollY, getViewportHeight, getViewportWidth, scrollBy, scrollTo} from "../src/native-api/scroll.js";
import {getNodeRect} from "../src/native-api/geometry.js";
import setFocus from "../src/native-api/focus.js";

const NO_HANDLE: CrNodeHandle | null = null;

type Call = [string, ...unknown[]];
const handle = 7 as unknown as CrNodeHandle;

function withNative(run: (calls: Call[]) => void): void {
  const calls: Call[] = [];
  const record =
    (name: string, value = 0) =>
    (...args: unknown[]) => {
      calls.push([name, ...args]);
      return value;
    };
  const previous = globalThis.__cr_native;
  globalThis.__cr_native = {
    scrollBy: record("scrollBy"),
    scrollTo: record("scrollTo"),
    setFocus: record("setFocus"),
    getNodeRect: record("getNodeRect"),
    getScrollX: record("getScrollX", 30),
    getScrollY: record("getScrollY", 40),
    getContentWidth: record("getContentWidth", 900),
    getContentHeight: record("getContentHeight", 100),
    getViewportWidth: record("getViewportWidth", 320),
    getViewportHeight: record("getViewportHeight", 200),
  } as unknown as typeof globalThis.__cr_native;
  try {
    run(calls);
  } finally {
    globalThis.__cr_native = previous;
  }
}

describe("node handle APIs take the handle refs deliver", () => {
  test.each([
    ["getScrollY", getScrollY],
    ["getContentHeight", getContentHeight],
    ["getViewportHeight", getViewportHeight],
    ["getMaxScroll", getMaxScroll],
    ["getScrollX", getScrollX],
    ["getContentWidth", getContentWidth],
    ["getViewportWidth", getViewportWidth],
    ["getMaxScrollX", getMaxScrollX],
  ])("%s of a null ref is 0 without asking the native shim", (_, read) => {
    withNative((calls) => {
      expect(read(NO_HANDLE)).toBe(0);
      expect(calls).toEqual([]);
    });
  });

  test("getNodeRect of a null ref is null", () => {
    withNative(() => {
      expect(getNodeRect(NO_HANDLE)).toBeNull();
    });
  });

  test("scrolling a null ref never reaches the native shim", () => {
    withNative((calls) => {
      scrollBy(NO_HANDLE, 10);
      scrollTo(NO_HANDLE, 10);
      scrollBy(NO_HANDLE, {x: 10});
      scrollTo(NO_HANDLE, {x: 10, y: 5});

      expect(calls).toEqual([]);
    });
  });

  test("focusing a null ref clears focus with handle 0", () => {
    withNative((calls) => {
      setFocus(NO_HANDLE);

      expect(calls).toEqual([["setFocus", 0]]);
    });
  });

  test("a bare number is rejected at compile time", () => {
    const raw = 5;
    const reject = () => {
      // @ts-expect-error
      getNodeRect(raw);
      // @ts-expect-error
      scrollTo(raw, 0);
      // @ts-expect-error
      setFocus(raw);
    };

    expect(typeof reject).toBe("function");
  });

  test("event and quad types are exported", () => {
    const quad: CrQuad = [0, 0, 1, 1];
    const button: Pick<CrPointerButtonEvent, "button"> = {button: 0};

    expect(quad).toHaveLength(4);
    expect(button.button).toBe(0);
  });
});

describe("scrollBy and scrollTo take either axis", () => {
  test("a bare number scrolls vertically", () => {
    withNative((calls) => {
      scrollBy(handle, 12);
      scrollTo(handle, 34);
      expect(calls).toEqual([
        ["scrollBy", handle, 12],
        ["scrollTo", handle, 34],
      ]);
    });
  });

  test("{x, y} reaches the native shim y first, and an axis left out stays put", () => {
    withNative((calls) => {
      scrollBy(handle, {x: 5});
      scrollBy(handle, {x: 5, y: 6});
      scrollTo(handle, {x: 50});
      scrollTo(handle, {y: 60});
      expect(calls).toEqual([
        ["scrollBy", handle, 0, 5],
        ["scrollBy", handle, 6, 5],
        ["scrollTo", handle, undefined, 50],
        ["scrollTo", handle, 60, undefined],
      ]);
    });
  });

  test("horizontal getters read the x scroll, width and range", () => {
    withNative(() => {
      expect([getScrollX(handle), getContentWidth(handle), getViewportWidth(handle), getMaxScrollX(handle)]).toEqual([30, 900, 320, 580]);
    });
  });

  test("the vertical range is 0 when the content fits", () => {
    withNative(() => {
      expect(getMaxScroll(handle)).toBe(0);
    });
  });
});
