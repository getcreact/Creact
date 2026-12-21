import {afterEach, beforeEach} from "bun:test";
import * as React from "react";

import {clearHostGlobals, setHostGlobals} from "./globals.js";
import {FakeInput} from "./input.js";
import {JsonEngineMock} from "./json-engine.js";
import resetHostState from "../../src/testing/host-state.js";
import {nodeForHandle} from "../../src/reconciler/node-registry.js";

export let engine: JsonEngineMock;
export let input: FakeInput;

export function childCountOf(handle: number): number {
  const node = nodeForHandle(handle);
  if (!node) throw new Error(`handle ${handle} is not registered`);

  return node.children.length;
}

interface CrHostDispatcher {
  useHostTransitionStatus(): unknown;
}

interface CrReactInternals {
  __CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE: {H: CrHostDispatcher};
}

export function hostDispatcher(): CrHostDispatcher {
  return (React as unknown as CrReactInternals).__CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE.H;
}

export async function outsideAct(run: () => Promise<void>): Promise<void> {
  const g = globalThis as {IS_REACT_ACT_ENVIRONMENT?: boolean};
  const actEnvironment = g.IS_REACT_ACT_ENVIRONMENT;
  g.IS_REACT_ACT_ENVIRONMENT = false;
  try {
    await run();
  } finally {
    g.IS_REACT_ACT_ENVIRONMENT = actEnvironment;
  }
}

export function installJsonHostPerTest(): void {
  beforeEach(() => {
    engine = new JsonEngineMock();
    input = new FakeInput();
    setHostGlobals({
      __cr_engine: engine,
      __cr_input: input,
      __cr_styles: {},
      __cr_force_json: true,
    });
    resetHostState();
  });

  afterEach(() => {
    clearHostGlobals();
    resetHostState();
  });
}
