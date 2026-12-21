import {resetRoutedEvents} from "../dom/routed-events.js";
import {CrTestEngine} from "./test-engine.js";
import {CrTestInput} from "./test-input.js";
import resetHostState from "./host-state.js";

export type CrTestEvent = {type: string} & Record<string, unknown>;

export interface CrTestHost {
  readonly engine: CrTestEngine;
  readonly input: CrTestInput;
  dispatchEvent(handle: number, event: CrTestEvent): void;
  click(handle: number): void;
  uninstall(): void;
}

const CLICK_SEQUENCE = ["pointerDown", "pointerUp", "click"] as const;

const PRIMARY_BUTTON = {x: 0, y: 0, button: 0};

function setHostGlobals(engine: CrTestEngine, input: CrTestInput): void {
  globalThis.__cr_engine = engine;
  globalThis.__cr_input = input;
  globalThis.__cr_force_json = true;
}

function clearHostGlobals(): void {
  globalThis.__cr_engine = undefined;
  globalThis.__cr_input = undefined;
  globalThis.__cr_force_json = undefined;
}

function forgetRenderedTree(engine: CrTestEngine): void {
  resetHostState();
  resetRoutedEvents();
  engine.clear();
}

export function installTestHost(): CrTestHost {
  const engine = new CrTestEngine();
  const input = new CrTestInput();
  setHostGlobals(engine, input);

  const dispatchEvent = (handle: number, event: CrTestEvent): void => {
    input.send(handle, {path: engine.ancestry(handle), ...event});
  };

  return {
    engine,
    input,
    dispatchEvent,
    click(handle) {
      for (const type of CLICK_SEQUENCE) dispatchEvent(handle, {...PRIMARY_BUTTON, type});
    },
    uninstall() {
      forgetRenderedTree(engine);
      clearHostGlobals();
    },
  };
}
