import {setElementRouting} from "../globals/element-routing.js";
import type {CrInputShim} from "../types/shims.js";
import {restoreControlledValue} from "./controlled.js";
import {startQuietEvents, stopQuietEvents} from "./event-interest.js";
import {flushCommands} from "./host-ops.js";
import {resetPseudoState, updatePseudoStateFromEvent} from "./pseudo-state.js";
import type {CrWireEvent} from "./event-types.js";
import {parseWireEvent} from "./wire-event.js";

interface CrEventDispatch {
  route(handle: number, wire: CrWireEvent, hostPath: readonly number[] | null): number;
  reset(): void;
}

const PATH_PSEUDO_STATE: ReadonlySet<string> = new Set(["pointerDown", "pointerUp"]);

interface CrInputBinding {
  input: CrInputShim;
  subscription: number;
}

let binding: CrInputBinding | null = null;

let dispatch: CrEventDispatch | null = null;

export function setEventDispatch(next: CrEventDispatch | null): void {
  dispatch = next;
}

function updatePseudoStates(handle: number, wire: CrWireEvent, hostPath: readonly number[] | null): void {
  if (PATH_PSEUDO_STATE.has(wire.type) && hostPath) {
    for (const pathHandle of hostPath) updatePseudoStateFromEvent(pathHandle, wire.type, wire);
  } else if (wire.echo !== true) {
    updatePseudoStateFromEvent(handle, wire.type, wire);
  }
}

function routeWithoutHandlers(handle: number, wire: CrWireEvent): number {
  if (wire.type === "change") restoreControlledValue(handle, wire);

  return 0;
}

function routeEvent(handle: number, eventJSON: string): number {
  const wire = parseWireEvent(eventJSON);
  if (!wire || wire.window === true) return 0;

  const hostPath = Array.isArray(wire.path) ? (wire.path as number[]) : null;
  updatePseudoStates(handle, wire, hostPath);

  const verdict = dispatch ? dispatch.route(handle, wire, hostPath) : routeWithoutHandlers(handle, wire);
  flushCommands();

  return verdict;
}

function bindInput(input: CrInputShim): void {
  binding = {input, subscription: input.subscribe(routeEvent)};
  startQuietEvents(input);
  if (dispatch) setElementRouting(input);
}

function unbindInput(): void {
  binding?.input.unsubscribe(binding.subscription);
  binding = null;
}

export function installInputRouter(): void {
  const input = globalThis.__cr_input;
  if (!input || binding?.input === input) return;

  if (binding) uninstallInputRouter();
  bindInput(input);
}

export function uninstallInputRouter(): void {
  unbindInput();
  stopQuietEvents();
  setElementRouting(null);
  dispatch?.reset();
  resetPseudoState();
}
