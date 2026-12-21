import {type CrElementLayer, installElementLayer} from "../dom/element-layer.js";
import {isResetButton, isSubmitButton} from "./elements/buttons.js";
import {dispatchSynthetic} from "./elements/synthetic-dispatch.js";
import {elementState, elementTag, reactPropsOf} from "./elements/element-record.js";
import {isDisabledControl} from "./elements/element-tree.js";
import {focusable, withDefaults} from "./elements/element-props.js";
import keyOf from "./elements/event-keys.js";
import {registerElementBehavior} from "./elements/registry.js";
import type {CrElementBehavior, CrElementState, CrProps, CrRoutedEvent} from "./elements/types.js";
import {inputTypeOf} from "./elements/tags.js";
import {controlChecked, controlValue} from "./elements/view.js";
import {formControls, formOf} from "./form-owner.js";
import {resetForm} from "./form-reset.js";
import {requestSubmit, requestSubmitFrom, runAction} from "./form-submit.js";
import {installValidation} from "./form-validation.js";
import type {CrInstance} from "./instance-types.js";

const TEXT_LIKE_TYPES: ReadonlySet<string> = new Set(["text", "search", "url", "tel", "email", "password", "number", "date", "datetime-local", "month", "week", "time"]);

function isSingleLineField(node: CrInstance): boolean {
  return elementTag(node) === "input" && TEXT_LIKE_TYPES.has(inputTypeOf(reactPropsOf(node)));
}

function isTextField(node: CrInstance): boolean {
  return elementTag(node) === "textarea" || isSingleLineField(node);
}

function implicitSubmit(field: CrInstance): void {
  const form = formOf(field);
  if (!form) return;

  const button = formControls(form).find(isSubmitButton);
  if (button) {
    if (isDisabledControl(button)) return;

    const {defaultPrevented} = dispatchSynthetic(button, "click", {detail: 0, button: 0});
    if (!defaultPrevented) requestSubmit(form, button);

    return;
  }

  if (formControls(form).filter(isSingleLineField).length <= 1) requestSubmit(form, null);
}

function isEnterKey(event: CrRoutedEvent): boolean {
  return event.type === "keyDown" && keyOf(event) === "Enter" && !event.repeat && !event.isComposing;
}

function trackFieldValue(node: CrInstance, event: CrRoutedEvent): void {
  if (event.type !== "change" || typeof event.value !== "string") return;

  elementState(node).value = event.value;
}

function uncontrolledValue(props: CrProps, state: CrElementState): CrProps {
  if (props.value !== undefined) return props;

  if (typeof state.value === "string") return {...props, value: state.value};

  if (props.defaultValue != null) return {...props, value: String(props.defaultValue)};

  return props;
}

function buttonActivation(node: CrInstance, event: CrRoutedEvent, prevented: boolean): void {
  if (event.type !== "click" || prevented || isDisabledControl(node)) return;

  const reset = isResetButton(node);
  if (!reset && !isSubmitButton(node)) return;

  const form = formOf(node);
  if (!form) return;

  if (reset) resetForm(form);
  else requestSubmit(form, node);
}

const inputBehavior: CrElementBehavior = {
  props: (props, state) => (TEXT_LIKE_TYPES.has(inputTypeOf(props)) ? uncontrolledValue(props, state) : props),
  event(node, event, prevented) {
    if (!prevented && isEnterKey(event) && isSingleLineField(node)) implicitSubmit(node);

    if (isTextField(node)) trackFieldValue(node, event);

    buttonActivation(node, event, prevented);
  },
};

const formsLayer: Partial<CrElementLayer> = {
  checked: controlChecked,
  value: controlValue,
  requestSubmit: requestSubmitFrom,
  submit: (form) => runAction(form, reactPropsOf(form).action, null),
  reset: resetForm,
  formControls,
};

function buttonDefaults(props: CrProps): CrProps {
  if (props.role !== undefined && props.role !== "button") return focusable(props);

  return withDefaults(props, {role: "button"});
}

function textareaProps(props: CrProps, state: CrElementState): CrProps {
  return uncontrolledValue(withDefaults(props, {multiline: true}), state);
}

export function installForms(): void {
  registerElementBehavior("input", inputBehavior);
  registerElementBehavior("textarea", {props: textareaProps, event: trackFieldValue});
  registerElementBehavior("button", {props: buttonDefaults, event: buttonActivation});
  installElementLayer(formsLayer);
  installValidation();
}
