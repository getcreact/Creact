import {isDisabledControl} from "./elements/element-tree.js";
import {elementTag, reactPropsOf} from "./elements/element-record.js";
import {isOptionDisabled, optionValue, selectedOptions} from "./elements/options.js";
import {inputTypeOf, isButtonInput, isCheckable} from "./elements/tags.js";
import {controlChecked, controlValue} from "./elements/view.js";
import {formControls} from "./form-owner.js";
import type {CrInstance} from "./instance-types.js";

export interface CrFormDataLike {
  append(name: string, value: string): void;
}

function createFormData(): CrFormDataLike {
  const Installed = (globalThis as {FormData?: new () => CrFormDataLike}).FormData;
  if (typeof Installed !== "function") {
    throw new TypeError("creact: a form was submitted but the FormData global is not installed");
  }

  return new Installed();
}

function submittedValues(control: CrInstance, submitter: CrInstance | null): readonly string[] {
  const tag = elementTag(control);
  if (tag === "select") {
    return selectedOptions(control)
      .filter((option) => !isOptionDisabled(option))
      .map(optionValue);
  }

  const props = reactPropsOf(control);
  if (tag === "button" || (tag === "input" && isButtonInput(props))) {
    return control === submitter ? [controlValue(control)] : [];
  }

  if (tag === "input") {
    const type = inputTypeOf(props);
    if (type === "file" || (isCheckable(props) && !controlChecked(control))) return [];
  }

  return [controlValue(control)];
}

export function formDataOf(form: CrInstance, submitter: CrInstance | null = null): CrFormDataLike {
  const data = createFormData();
  for (const control of formControls(form)) {
    const name = reactPropsOf(control).name;
    if (typeof name !== "string" || name === "" || isDisabledControl(control)) continue;

    for (const value of submittedValues(control, submitter)) data.append(name, value);
  }

  return data;
}
