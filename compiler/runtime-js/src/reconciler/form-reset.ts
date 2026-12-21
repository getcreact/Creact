import {dispatchSynthetic} from "./elements/synthetic-dispatch.js";
import {elementState, elementTag, elementUpdated, reactPropsOf} from "./elements/element-record.js";
import {isCheckable} from "./elements/tags.js";
import {formControls} from "./form-owner.js";
import {forgetUserValidity} from "./form-validation.js";
import {opSetProps} from "./host-ops.js";
import type {CrInstance} from "./instance-types.js";
import {refreshElement} from "./instances.js";

function resetControl(control: CrInstance): void {
  const tag = elementTag(control);
  const props = reactPropsOf(control);
  const state = elementState(control);
  if (tag === "select") {
    delete state.value;
    refreshElement(control);
    elementUpdated(control, props);
  } else if (tag === "input" && isCheckable(props)) {
    if (props.checked !== undefined) return;

    state.checked = !!props.defaultChecked;
    refreshElement(control);
  } else if (tag === "input" || tag === "textarea") {
    if (props.value != null) return;

    const value = props.defaultValue == null ? "" : String(props.defaultValue);
    state.value = value;
    refreshElement(control);
    opSetProps(control.hostHandle, {value});
  }
}

export function resetForm(form: CrInstance): void {
  if (dispatchSynthetic(form, "reset").defaultPrevented) return;

  for (const control of formControls(form)) {
    resetControl(control);
    forgetUserValidity(control);
  }
}
