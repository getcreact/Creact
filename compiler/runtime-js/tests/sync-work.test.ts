import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {flushSyncWork, setSyncWorkFlusher} from "../src/reconciler/sync-work.js";

describe("flushSyncWork", () => {
  let installed: (() => void) | null = null;
  beforeEach(() => {
    installed = setSyncWorkFlusher(null);
  });
  afterEach(() => {
    setSyncWorkFlusher(installed);
  });

  test("does nothing without a flusher", () => {
    expect(() => flushSyncWork()).not.toThrow();
  });

  test("calls the registered flusher once per flush", () => {
    let calls = 0;
    setSyncWorkFlusher(() => calls++);
    flushSyncWork();
    flushSyncWork();

    expect(calls).toBe(2);
  });

  test("the last registered flusher wins", () => {
    const calls: string[] = [];
    setSyncWorkFlusher(() => calls.push("first"));
    setSyncWorkFlusher(() => calls.push("second"));
    flushSyncWork();

    expect(calls).toEqual(["second"]);
  });

  test("setting a flusher returns the one it replaces", () => {
    const first = () => {};
    setSyncWorkFlusher(first);

    expect(setSyncWorkFlusher(null)).toBe(first);
  });

  test("null clears the flusher", () => {
    let calls = 0;
    setSyncWorkFlusher(() => calls++);
    setSyncWorkFlusher(null);
    flushSyncWork();

    expect(calls).toBe(0);
  });
});
