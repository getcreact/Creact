import {describe, expect, test} from "bun:test";

import "../src/reconciler/on-demand/rootstyles.js";
import type {CrRootContainer} from "../src/reconciler/instance-types.js";
import {emptyRootContainer} from "../src/reconciler/node.js";
import {trackRootContainer, untrackRootContainer} from "../src/reconciler/root-style.js";
import {OP_SET_PROPS} from "../src/reconciler/wire/opcodes.js";
import {hostGlobals, setHostGlobals} from "./support/globals.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {allCommands, RingEngineMock, SMALL_CAPACITY} from "./support/ring.js";
import resetHostState from "../src/testing/host-state.js";

installJsonHostPerTest();

function trackNewRoot(handle: number): CrRootContainer {
  const container = emptyRootContainer(handle);
  trackRootContainer(container);

  return container;
}

function changeTables(styles: Record<string, Record<string, unknown>>): void {
  hostGlobals.__cr_styles = styles;
  globalThis.__cr_onTablesChanged?.();
}

describe("root container style", () => {
  test("a root without :root or body rules is sent nothing", () => {
    trackNewRoot(1);

    expect(engine.calls).toEqual([]);
  });

  test("the first send carries only what the rules add to the full-size base", () => {
    changeTables({"&:root": {opacity: 0.5}, "&body": {backgroundColor: "#101010"}});
    trackNewRoot(1);

    expect(engine.propsSentTo(1)).toEqual([{opacity: 0.5, backgroundColor: "#101010"}]);
  });

  test("body wins over :root and a rule can override the base size", () => {
    changeTables({"&:root": {opacity: 0.5, width: 320}, "&body": {opacity: 0.8}});
    trackNewRoot(1);

    expect(engine.propsSentTo(1)).toEqual([{width: 320, opacity: 0.8}]);
  });

  test("a table change sends only the changed property", () => {
    changeTables({"&body": {backgroundColor: "#101010", opacity: 0.5}});
    trackNewRoot(1);
    changeTables({"&body": {backgroundColor: "#101010", opacity: 1}});

    expect(engine.propsSentTo(1)).toEqual([{backgroundColor: "#101010", opacity: 0.5}, {opacity: 1}]);
  });

  test("a removed rule resets its property with null and restores the base size", () => {
    changeTables({"&body": {opacity: 0.5, width: 320}});
    trackNewRoot(1);
    changeTables({});

    expect(engine.propsSentTo(1)[1]).toEqual({width: "100%", opacity: null});
  });

  test("a style change that leaves the root rules alone sends nothing", () => {
    changeTables({"&body": {opacity: 0.5}});
    trackNewRoot(1);
    engine.calls.length = 0;
    changeTables({"&body": {opacity: 0.5}, card: {padding: 4}});
    globalThis.__cr_onVarsChanged?.();
    globalThis.__cr_invalidateViewport?.();

    expect(engine.calls).toEqual([]);
  });

  test("every tracked root gets the update", () => {
    trackNewRoot(1);
    trackNewRoot(2);
    changeTables({"&body": {opacity: 0.5}});

    expect(engine.propsSentTo(1)).toEqual([{opacity: 0.5}]);
    expect(engine.propsSentTo(2)).toEqual([{opacity: 0.5}]);
  });

  test("an untracked root is no longer updated", () => {
    const first = trackNewRoot(1);
    trackNewRoot(2);
    untrackRootContainer(first);
    changeTables({"&body": {opacity: 0.5}});

    expect(engine.propsSentTo(1)).toEqual([]);
    expect(engine.propsSentTo(2)).toEqual([{opacity: 0.5}]);
  });

  test("a style change after the last root left sends nothing", () => {
    untrackRootContainer(trackNewRoot(1));
    changeTables({"&body": {opacity: 0.5}});

    expect(engine.calls).toEqual([]);
  });

  test("tracking again after the last root left applies the current style", () => {
    untrackRootContainer(trackNewRoot(1));
    changeTables({"&body": {opacity: 0.5}});

    trackNewRoot(2);
    changeTables({"&body": {opacity: 1}});

    expect(engine.propsSentTo(2)).toEqual([{opacity: 0.5}, {opacity: 1}]);
  });

  test("without an engine a style change is ignored", () => {
    trackNewRoot(1);
    delete hostGlobals.__cr_engine;
    changeTables({"&body": {opacity: 0.5}});
    hostGlobals.__cr_engine = engine;
    changeTables({"&body": {opacity: 0.5}});

    expect(engine.propsSentTo(1)).toEqual([{opacity: 0.5}]);
  });
});

describe("root container style on the command ring", () => {
  function installRootStyleRing(): RingEngineMock {
    const ringEngine = new RingEngineMock(SMALL_CAPACITY);
    setHostGlobals({__cr_engine: ringEngine, __cr_styles: {"&body": {opacity: 0.5}}});
    resetHostState();

    return ringEngine;
  }

  function setPropsCount(ringEngine: RingEngineMock): number {
    return allCommands(ringEngine).filter((cmd) => cmd.op === OP_SET_PROPS).length;
  }

  test("does not flush when no root style was sent", async () => {
    const ringEngine = installRootStyleRing();
    trackNewRoot(1);
    globalThis.__cr_onVarsChanged?.();

    expect(ringEngine.flushed).toHaveLength(0);
  });

  test("flushes once when a root's style was sent", async () => {
    const ringEngine = installRootStyleRing();
    trackNewRoot(1);

    changeTables({"&body": {opacity: 1}});

    expect(ringEngine.flushed).toHaveLength(1);
    expect(setPropsCount(ringEngine)).toBe(2);
  });
});
