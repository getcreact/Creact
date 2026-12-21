import {type CrElementLayer, installElementLayer} from "../dom/element-layer.js";
import setFocus from "../native-api/focus.js";
import {deferToCommitEnd} from "./commit-batch.js";
import {dispatchSynthetic} from "./elements/synthetic-dispatch.js";
import {elementState, elementTag, reactPropsOf} from "./elements/element-record.js";
import {isMounted} from "./elements/element-tree.js";
import {registerElementBehavior} from "./elements/registry.js";
import type {CrElementBehavior, CrRoutedEvent} from "./elements/types.js";
import {inputTypeOf} from "./elements/tags.js";
import {observeUserChanges} from "./elements/view.js";
import {descendantControls, formControls, radioGroup} from "./form-owner.js";
import type {CrInstance} from "./instance-types.js";
import {refreshElement} from "./instances.js";
import type {CrValidityMarker} from "./style/types.js";
import type {CrNodeHandle} from "./types.js";
import {fieldOf, firstFailedConstraint, isValid, validityOf, willValidate} from "./validity.js";
import type {CrValidityState} from "./validity-types.js";
import {validationMessageFor} from "./validity-messages.js";

const LISTED_TAGS: ReadonlySet<string> = new Set(["input", "select", "textarea", "button", "fieldset", "output"]);

function validityMarker(node: CrInstance): CrValidityMarker | undefined {
  if (!willValidate(node)) return undefined;

  const validity = isValid(node) ? "valid" : "invalid";

  return elementState(node).validityShown === true ? `user-${validity}` : validity;
}

function syncMarker(node: CrInstance): void {
  if (!isMounted(node)) return;

  const marker = validityMarker(node);
  if (node.validity === marker) return;

  node.validity = marker;
  refreshElement(node);
}

function isRadio(node: CrInstance): boolean {
  return elementTag(node) === "input" && inputTypeOf(reactPropsOf(node)) === "radio";
}

function syncValidity(node: CrInstance): void {
  for (const control of isRadio(node) ? radioGroup(node) : [node]) syncMarker(control);
}

function queueValiditySync(node: CrInstance): void {
  deferToCommitEnd(syncValidity, node);
}

function queueDescendantSync(fieldset: CrInstance): void {
  for (const control of descendantControls(fieldset)) queueValiditySync(control);
}

function markEdited(node: CrInstance): void {
  elementState(node).editedByUser = true;
  syncValidity(node);
}

function showValidity(node: CrInstance): void {
  elementState(node).validityShown = true;
  syncValidity(node);
}

function userChanged(node: CrInstance): void {
  elementState(node).editedByUser = true;
  showValidity(node);
}

function noteUserEdit(node: CrInstance, event: CrRoutedEvent): void {
  if (event.type === "change" && typeof event.value === "string") markEdited(node);
  else if (event.type === "blur" && elementState(node).editedByUser === true) showValidity(node);
}

export function forgetUserValidity(node: CrInstance): void {
  const state = elementState(node);
  delete state.editedByUser;
  delete state.validityShown;
  syncValidity(node);
}

function controlsToCheck(node: CrInstance): CrInstance[] {
  const tag = elementTag(node);
  if (tag === "form") return formControls(node);

  return tag === "fieldset" ? descendantControls(node) : [node];
}

function invalidControls(node: CrInstance): CrInstance[] {
  return controlsToCheck(node).filter((control) => !isValid(control));
}

function fireInvalid(control: CrInstance): boolean {
  return !dispatchSynthetic(control, "invalid", {}, false).defaultPrevented;
}

function checkValidity(node: CrInstance): boolean {
  const invalid = invalidControls(node);
  for (const control of invalid) fireInvalid(control);

  return invalid.length === 0;
}

function focusFirstReported(invalid: readonly CrInstance[]): void {
  let focused = false;
  for (const control of invalid) {
    if (!fireInvalid(control) || focused) continue;

    setFocus(control.hostHandle as CrNodeHandle);
    focused = true;
  }
}

export function reportValidity(node: CrInstance): boolean {
  for (const control of controlsToCheck(node)) showValidity(control);
  const invalid = invalidControls(node);
  focusFirstReported(invalid);

  return invalid.length === 0;
}

function validityOfListed(node: CrInstance): CrValidityState | undefined {
  return LISTED_TAGS.has(elementTag(node) ?? "") ? validityOf(node) : undefined;
}

function validationMessage(node: CrInstance): string {
  const field = fieldOf(node);

  return validationMessageFor(field, firstFailedConstraint(field));
}

function setCustomValidity(node: CrInstance, message: string): void {
  elementState(node).customValidity = message;
  syncValidity(node);
}

const validationLayer: Partial<CrElementLayer> = {
  validity: validityOfListed,
  validationMessage,
  willValidate,
  checkValidity,
  reportValidity,
  setCustomValidity,
};

const controlBehavior: CrElementBehavior = {
  mounted: queueValiditySync,
  updated: queueValiditySync,
  event: noteUserEdit,
};

export function installValidation(): void {
  for (const tag of ["input", "select", "textarea", "button"]) {
    registerElementBehavior(tag, controlBehavior);
  }
  registerElementBehavior("fieldset", {updated: queueDescendantSync});
  observeUserChanges(userChanged);
  installElementLayer(validationLayer);
}
