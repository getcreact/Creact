import {describe, expect, test} from "bun:test";

import {isEventProp} from "../src/reconciler/event-handlers.js";
import {handlerPropFor, SUPPORTED_EVENT_PROPS} from "../src/reconciler/event-specs.js";
import {isHandledEventProp} from "../src/reconciler/handler-table.js";
import {specOf, WIRE_TYPES} from "./support/event-wire-types.js";

const REACT_DOM_COMMON_HANDLERS = [
  "onClick",
  "onDoubleClick",
  "onContextMenu",
  "onMouseDown",
  "onMouseEnter",
  "onPointerOver",
  "onPointerCancel",
  "onGotPointerCapture",
  "onWheel",
  "onScroll",
  "onKeyDown",
  "onKeyPress",
  "onFocus",
  "onBlur",
  "onInput",
  "onBeforeInput",
  "onChange",
  "onSubmit",
  "onCopy",
  "onPaste",
  "onCompositionStart",
  "onTransitionEnd",
];

const rowProps = WIRE_TYPES.map((wireType) => specOf(wireType).prop);

const handlerProps = WIRE_TYPES.flatMap((wireType) => specOf(wireType).handlerProps);

describe("SUPPORTED_EVENT_PROPS", () => {
  test("every row has its own prop", () => {
    expect(new Set(rowProps).size).toBe(WIRE_TYPES.length);
  });

  test.each(handlerProps)("%s is an event prop", (prop) => {
    expect(isEventProp(prop)).toBe(true);
  });

  test("holds exactly the row props plus every alias", () => {
    expect([...SUPPORTED_EVENT_PROPS].sort()).toEqual([...handlerProps].sort());
  });

  test.each(REACT_DOM_COMMON_HANDLERS)("supports React DOM's %s", (prop) => {
    expect(SUPPORTED_EVENT_PROPS.has(prop)).toBe(true);
  });
});

describe("isHandledEventProp", () => {
  test.each(REACT_DOM_COMMON_HANDLERS)("handles the capture twin of %s", (prop) => {
    expect(isHandledEventProp(`${prop}Capture`)).toBe(true);
  });

  test("does not handle an unknown event prop", () => {
    expect(isHandledEventProp("onFrobnicate")).toBe(false);
  });
});

describe("handlerPropFor", () => {
  test.each([
    ["textInput", "onBeforeInput"],
    ["transitionend", "onTransitionEnd"],
  ])("answers %s from the table with %s", (wireType, prop) => {
    expect(handlerPropFor(wireType)).toBe(prop);
  });

  test.each([
    ["customThing", "onCustomThing"],
    ["toString", "onToString"],
  ])("falls back to on plus the capitalized type for %s", (wireType, prop) => {
    expect(handlerPropFor(wireType)).toBe(prop);
  });
});
