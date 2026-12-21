import {elementLayer} from "../dom/element-layer.js";
import domError from "../globals/dom-error.js";
import {isSubmitButton} from "./elements/buttons.js";
import {dispatchSynthetic} from "./elements/synthetic-dispatch.js";
import {fiberOf, reactPropsOf} from "./elements/element-record.js";
import {hostAncestorWithTag} from "./elements/element-tree.js";
import {controlValue} from "./elements/view.js";
import {formDataOf} from "./form-data.js";
import {formOf} from "./form-owner.js";
import {startFormTransition} from "./form-transition.js";
import {reportValidity} from "./form-validation.js";
import type {CrInstance} from "./instance-types.js";
import {publicInstanceFor} from "./public-instance.js";

const FORM_METHODS: ReadonlySet<string> = new Set(["get", "post", "dialog"]);

function formMethod(value: unknown): string {
  const method = String(value ?? "").toLowerCase();

  return FORM_METHODS.has(method) ? method : "get";
}

function skipsValidation(form: CrInstance, submitter: CrInstance | null): boolean {
  return !!reactPropsOf(form).noValidate || !!(submitter && reactPropsOf(submitter).formNoValidate);
}

function submitMethod(form: CrInstance, submitter: CrInstance | null): string {
  return formMethod((submitter ? reactPropsOf(submitter).formMethod : undefined) ?? reactPropsOf(form).method);
}

function closeOwningDialog(form: CrInstance, submitter: CrInstance | null): void {
  const dialog = hostAncestorWithTag(form, "dialog");
  if (dialog) elementLayer.close?.(dialog, submitter ? controlValue(submitter) : undefined);
}

export function runAction(form: CrInstance, action: unknown, submitter: CrInstance | null): void {
  if (typeof action !== "function") {
    if (submitMethod(form, submitter) === "dialog") closeOwningDialog(form, submitter);

    return;
  }

  const formData = formDataOf(form, submitter);
  const pending = {pending: true, data: formData, method: formMethod(reactPropsOf(form).method), action};
  startFormTransition(fiberOf(form), pending, action, formData);
}

export function requestSubmit(form: CrInstance, submitter: CrInstance | null = null): boolean {
  if (!skipsValidation(form, submitter) && !reportValidity(form)) return false;

  const submitterView = submitter ? publicInstanceFor(submitter) : null;
  if (dispatchSynthetic(form, "submit", {submitter: submitterView}).defaultPrevented) return false;

  const action = (submitter ? reactPropsOf(submitter).formAction : undefined) ?? reactPropsOf(form).action;
  runAction(form, action, submitter);

  return true;
}

export function requestSubmitFrom(form: CrInstance, submitter: CrInstance | null): void {
  if (submitter && !isSubmitButton(submitter)) {
    throw new TypeError("form.requestSubmit(): the submitter is not a submit button");
  }

  if (submitter && formOf(submitter) !== form) {
    throw domError("form.requestSubmit(): the submitter is not in this form", "NotFoundError");
  }

  requestSubmit(form, submitter);
}
