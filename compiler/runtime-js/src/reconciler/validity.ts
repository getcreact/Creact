import {isSubmitButton} from "./elements/buttons.js";
import {elementTag, reactPropsOf} from "./elements/element-record.js";
import {hostAncestorWithTag, isDisabledControl} from "./elements/element-tree.js";
import {inputTypeOf} from "./elements/tags.js";
import {controlValue} from "./elements/view.js";
import type {CrInstance} from "./instance-types.js";
import {isTextInputType} from "./style/input-types.js";
import {failsConstraint, VALIDITY_FLAGS} from "./validity-constraints.js";
import type {CrField, CrValidityFlag, CrValidityState} from "./validity-types.js";

const VALIDATED_TAGS: ReadonlySet<string> = new Set(["input", "select", "textarea", "button"]);

const BARRED_INPUT_TYPES: ReadonlySet<string> = new Set(["hidden", "reset", "button"]);

function isTextControl(tag: string, type: string): boolean {
  return tag === "textarea" || (tag === "input" && isTextInputType(type));
}

export function fieldOf(node: CrInstance): CrField {
  const props = reactPropsOf(node);
  const tag = elementTag(node) ?? "";
  const type = tag === "input" ? inputTypeOf(props) : tag;
  const value = tag === "select" ? "" : controlValue(node);

  return {node, props, tag, type, value};
}

function barred(field: CrField): boolean {
  const {node, props, tag, type} = field;
  if (tag === "button") return !isSubmitButton(node);

  if (BARRED_INPUT_TYPES.has(type) || isDisabledControl(node)) return true;

  if (props.readOnly && isTextControl(tag, type)) return true;

  return hostAncestorWithTag(node, "datalist") !== null;
}

function isCandidate(field: CrField): boolean {
  return VALIDATED_TAGS.has(field.tag) && !barred(field);
}

export function willValidate(node: CrInstance): boolean {
  return VALIDATED_TAGS.has(elementTag(node) ?? "") && isCandidate(fieldOf(node));
}

export function firstFailedConstraint(field: CrField): CrValidityFlag | null {
  if (!isCandidate(field)) return null;

  return VALIDITY_FLAGS.find((flag) => failsConstraint(flag, field)) ?? null;
}

export function isValid(node: CrInstance): boolean {
  return firstFailedConstraint(fieldOf(node)) === null;
}

export function validityOf(node: CrInstance): CrValidityState {
  const field = fieldOf(node);
  const checked = isCandidate(field);
  const state = {valid: true} as Record<CrValidityFlag | "valid", boolean>;
  for (const flag of VALIDITY_FLAGS) {
    state[flag] = checked && failsConstraint(flag, field);
    if (state[flag]) state.valid = false;
  }

  return Object.freeze(state);
}
