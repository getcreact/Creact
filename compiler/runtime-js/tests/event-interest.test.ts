import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {forgetHeardEvents, noteEventHandlers, noteEventListener, startQuietEvents, stopQuietEvents} from "../src/reconciler/event-interest.js";
import {installHandlerInterest} from "../src/reconciler/handler-interest.js";
import {specOf} from "./support/event-wire-types.js";

const QUIET_TYPES = ["wheel", "transitionrun", "transitionstart", "transitionend", "transitioncancel", "animationstart", "animationiteration", "animationend", "animationcancel"];

let quiet: string[] = [];

function startRecording(): void {
  startQuietEvents({
    subscribe: () => 1,
    unsubscribe: () => {},
    setQuietEvents(types: string) {
      quiet = types === "" ? [] : types.split(" ");
    },
  });
}

beforeEach(() => {
  forgetHeardEvents();
  installHandlerInterest();
});

afterEach(() => {
  stopQuietEvents();
  quiet = [];
});

describe("event interest", () => {
  test("wheel and motion events stay quiet until something listens for them", () => {
    startRecording();

    expect([...quiet].sort()).toEqual([...QUIET_TYPES].sort());
  });

  test("an onWheel or onAnimationEndCapture prop makes its event heard", () => {
    startRecording();
    noteEventHandlers({onWheel: () => {}, onAnimationEndCapture: () => {}, onClick: () => {}});

    expect(quiet).toEqual(QUIET_TYPES.filter((type) => type !== "wheel" && type !== "animationend"));
  });

  test("a listener added by event type makes its event heard", () => {
    startRecording();
    noteEventListener("transitionend");

    expect(quiet).toEqual(QUIET_TYPES.filter((type) => type !== "transitionend"));
  });

  test("stopping hands every event back to the host", () => {
    startRecording();
    stopQuietEvents();

    expect(quiet).toEqual([]);
  });

  test("every quiet event is heard through the handler prop of its spec", () => {
    startRecording();
    for (const type of QUIET_TYPES) noteEventHandlers({[specOf(type).prop]: () => {}});

    expect(quiet).toEqual([]);
  });
});
