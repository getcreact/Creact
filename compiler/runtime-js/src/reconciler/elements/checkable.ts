import setFocus from "../../native-api/focus.js";
import {radioGroup} from "../form-owner.js";
import type {CrInstance} from "../instance-types.js";
import {refreshElement} from "../instances.js";
import type {CrNodeHandle} from "../types.js";
import {elementState, elementTag, reactPropsOf} from "./element-record.js";
import {focusable} from "./element-props.js";
import {acceptsUserInput, isDisabledControl} from "./element-tree.js";
import keyOf from "./event-keys.js";
import {syncPart} from "./parts.js";
import {dispatchSynthetic} from "./synthetic-dispatch.js";
import {inputTypeOf, isCheckable} from "./tags.js";
import {CheckablePart, type CrElementState, type CrProps, type CrRoutedEvent} from "./types.js";
import {controlChecked, controlValue, fireChange, userChanged} from "./view.js";

function isRadio(node: CrInstance): boolean {
  return inputTypeOf(reactPropsOf(node)) === "radio";
}

function isCheckedControlled(node: CrInstance): boolean {
  return reactPropsOf(node).checked !== undefined;
}

export function checkedProps(props: CrProps, state: CrElementState): CrProps {
  const checked = props.checked !== undefined ? !!props.checked : typeof state.checked === "boolean" ? state.checked : !!props.defaultChecked;

  return focusable({...props, checked});
}

function setChecked(node: CrInstance, checked: boolean): void {
  const state = elementState(node);
  if (!isCheckedControlled(node)) {
    state.checked = checked;
    refreshElement(node);
  }

  state.pendingChecked = checked;
  fireChange(node, {checked, value: controlValue(node)});
  delete state.pendingChecked;
  refreshElement(node);
  userChanged(node);
}

function uncheckOtherRadios(node: CrInstance): void {
  for (const other of radioGroup(node)) {
    if (other === node || isCheckedControlled(other) || !controlChecked(other)) continue;

    elementState(other).checked = false;
    refreshElement(other);
  }
}

function toggle(node: CrInstance): void {
  if (!acceptsUserInput(node)) return;

  if (!isRadio(node)) {
    setChecked(node, !controlChecked(node));

    return;
  }

  if (controlChecked(node)) return;

  uncheckOtherRadios(node);
  setChecked(node, true);
}

function clickAndToggle(node: CrInstance, detail: number): void {
  const {defaultPrevented} = dispatchSynthetic(node, "click", {detail, button: 0});
  if (!defaultPrevented) toggle(node);
}

function moveInRadioGroup(node: CrInstance, step: number): void {
  const group = radioGroup(node).filter((radio) => !isDisabledControl(radio));
  const at = Math.max(0, group.indexOf(node));
  const next = group[(at + step + group.length) % group.length];
  if (!next) return;

  setFocus(next.hostHandle as CrNodeHandle);
  toggle(next);
}

function radioStep(key: string): number {
  if (key === "ArrowDown" || key === "ArrowRight") return 1;

  return key === "ArrowUp" || key === "ArrowLeft" ? -1 : 0;
}

export function checkableEvent(node: CrInstance, event: CrRoutedEvent, prevented: boolean): boolean {
  if (event.type === "click") {
    if (!prevented) toggle(node);

    return false;
  }

  if (event.type !== "keyDown" || prevented || !acceptsUserInput(node)) return false;

  const key = keyOf(event);
  if (key === " ") {
    if (!event.repeat) clickAndToggle(node, 0);

    return true;
  }

  const step = isRadio(node) ? radioStep(key) : 0;
  if (step === 0) return false;

  moveInRadioGroup(node, step);

  return true;
}

export function syncCheckParts(node: CrInstance): void {
  if (node.hostHandle === 0) return;

  const props = node.rawProps;
  syncPart(node, isRadio(node) ? CheckablePart.RadioDot : CheckablePart.Checkmark, {
    checked: props.checked,
    disabled: props.disabled,
    indeterminate: props.indeterminate,
  });
}

export function activateCheckable(node: CrInstance): boolean {
  if (elementTag(node) !== "input" || !isCheckable(reactPropsOf(node))) return false;

  clickAndToggle(node, 1);

  return true;
}
