import {describe, expect, test} from "bun:test";

import {eventSpecFor} from "../src/reconciler/event-specs.js";
import {NOT_BUBBLING, NOT_CANCELABLE, specOf, WIRE_TYPES, wireTypesWhere} from "./support/event-wire-types.js";

describe("eventSpecFor", () => {
  test("describes click as a bubbling, cancelable event that disabled controls skip", () => {
    expect(specOf("click")).toEqual({
      type: "click",
      prop: "onClick",
      handlerProps: ["onClick"],
      captureProps: ["onClickCapture"],
      bubbles: true,
      cancelable: true,
      windowType: "click",
      skipWhenDisabled: true,
    });
  });

  test("maps doubleClick to dblclick and onDoubleClick", () => {
    expect(specOf("doubleClick")).toMatchObject({type: "dblclick", prop: "onDoubleClick"});
  });

  test("maps textInput to beforeinput, with onTextInput as a second handler prop", () => {
    expect(specOf("textInput")).toMatchObject({type: "beforeinput", prop: "onBeforeInput", handlerProps: ["onBeforeInput", "onTextInput"]});
  });

  test.each([
    ["focus", "focusin"],
    ["blur", "focusout"],
  ])("%s bubbles and reaches window listeners as %s", (wireType, windowType) => {
    expect(specOf(wireType)).toMatchObject({bubbles: true, windowType});
  });

  test("only enter, leave and scroll events stay on their target", () => {
    expect(wireTypesWhere((spec) => !spec.bubbles)).toEqual(NOT_BUBBLING);
  });

  test.each(NOT_BUBBLING)("the non-bubbling %s has no window type", (wireType) => {
    expect(specOf(wireType).windowType).toBeNull();
  });

  test.each(WIRE_TYPES.filter((wireType) => /^(transition|animation)/.test(wireType)))("%s bubbles without a window type", (wireType) => {
    expect(specOf(wireType)).toMatchObject({bubbles: true, windowType: null});
  });

  test("cancelable follows the UI Events, Pointer Events and CSS motion specs", () => {
    expect(wireTypesWhere((spec) => !spec.cancelable)).toEqual(NOT_CANCELABLE);
  });

  test.each(["compositionStart", "textInput"])("%s is cancelable", (wireType) => {
    expect(specOf(wireType).cancelable).toBe(true);
  });

  test("only mouse presses, moves and clicks are skipped on disabled controls", () => {
    expect(wireTypesWhere((spec) => spec.skipWhenDisabled === true)).toEqual(["mouseDown", "mouseUp", "mouseMove", "click", "doubleClick"]);
  });

  test.each(["customThing", "toString", "constructor", "__proto__"])("knows nothing about %p", (wireType) => {
    expect(eventSpecFor(wireType)).toBeUndefined();
  });

  test.each([
    ["pointerDown", "followUps", ["mouseDown"]],
    ["keyDown", "followUps", ["keyPress"]],
    ["change", "leadIns", ["input"]],
  ] as const)("%s has the %s %p", (wireType, field, related) => {
    expect(specOf(wireType)[field]).toEqual([...related]);
  });

  test.each(WIRE_TYPES)("every follow-up and lead-in of %s names another row of the table", (wireType) => {
    const {followUps = [], leadIns = []} = specOf(wireType);

    expect([...followUps, ...leadIns].filter((related) => eventSpecFor(related) === undefined)).toEqual([]);
  });
});
