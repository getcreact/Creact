import type {CrInstance} from "../instance-types.js";
import {refreshElement} from "../instances.js";
import {publicInstanceFor} from "../public-instance.js";
import {dispatchSynthetic} from "./synthetic-dispatch.js";
import {elementState, elementTag, reactPropsOf} from "./element-record.js";
import {optionValue, selectValues} from "./options.js";
import {isCheckable} from "./tags.js";

type CrControlValue = string | readonly string[];

let userChangeObserver: ((node: CrInstance) => void) | null = null;

export function observeUserChanges(observer: (node: CrInstance) => void): void {
  userChangeObserver = observer;
}

export function userChanged(node: CrInstance): void {
  userChangeObserver?.(node);
}

export function controlValue(node: CrInstance): string {
  const tag = elementTag(node);
  if (tag === "select") return selectValues(node)[0] ?? "";

  if (tag === "option") return optionValue(node);

  const state = elementState(node);
  const props = reactPropsOf(node);
  if (typeof state.pendingValue === "string") return state.pendingValue;

  if (props.value != null) return String(props.value);

  if (typeof state.value === "string") return state.value;

  if (props.defaultValue != null) return String(props.defaultValue);

  return tag === "input" && isCheckable(props) ? "on" : "";
}

export function controlChecked(node: CrInstance): boolean {
  const state = elementState(node);
  if (typeof state.pendingChecked === "boolean") return state.pendingChecked;

  const props = reactPropsOf(node);
  if (props.checked !== undefined) return !!props.checked;

  if (typeof state.checked === "boolean") return state.checked;

  return !!props.defaultChecked;
}

export function fireChange(node: CrInstance, extra: Record<string, unknown>): void {
  const target = publicInstanceFor(node);
  dispatchSynthetic(node, "input", {target, ...extra});
  dispatchSynthetic(node, "change", {target, ...extra});
}

export function commitValue(node: CrInstance, value: CrControlValue, sync?: (node: CrInstance) => void): void {
  const state = elementState(node);
  if (reactPropsOf(node).value === undefined) state.value = value;

  state.pendingValue = value;
  sync?.(node);
  fireChange(node, {value});
  delete state.pendingValue;
  refreshElement(node);
  sync?.(node);
  userChanged(node);
}
