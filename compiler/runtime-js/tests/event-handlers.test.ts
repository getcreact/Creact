import {describe, expect, test} from "bun:test";

import {collectEventHandlers} from "../src/reconciler/event-handlers.js";
import type {CrCommonProps} from "../src/reconciler/types.js";

describe("collectEventHandlers", () => {
  test("returns null for empty props", () => {
    expect(collectEventHandlers({})).toBeNull();
  });

  test("returns null when no on* prop holds a function", () => {
    expect(collectEventHandlers({id: "a", onClick: "not a function", once: () => {}})).toBeNull();
  });

  test("keeps only functions under on* keys", () => {
    const onClick = () => {};
    const onKeyDownCapture = () => {};
    const render = () => {};

    expect(collectEventHandlers({onClick, onKeyDownCapture, render, online: render, onBlur: null})).toEqual({onClick, onKeyDownCapture});
  });
});

describe("CrCommonProps handler props", () => {
  test("types bubble and capture handlers with their event, and nothing else", () => {
    const props: CrCommonProps = {
      onClickCapture: (e) => void e.clientX,
      onWheel: (e) => void e.deltaY,
      onPasteCapture: (e) => void e.clipboardData.getData("text"),
      tabIndex: 0,
      title: "x",
    };
    type HasBogus = "onFrobnicateCapture" extends keyof CrCommonProps ? true : false;
    const hasBogus: HasBogus = false;

    expect(Object.keys(props)).toHaveLength(5);
    expect(hasBogus).toBe(false);
  });
});
