import {clearHostGlobals, hostGlobals} from "./globals.js";
import type {RingEngineMock} from "./ring.js";
import resetHostState from "../../src/testing/host-state.js";

export function installRingEngine(engine: RingEngineMock): () => void {
  hostGlobals.__cr_engine = engine;
  clearHostGlobals("__cr_force_json");
  resetHostState();

  return () => {
    clearHostGlobals("__cr_engine");
    resetHostState();
  };
}
