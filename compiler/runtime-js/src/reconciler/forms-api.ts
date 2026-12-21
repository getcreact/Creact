import type {CrFormData} from "../globals/form-data.js";
import {elementTag} from "./elements/element-record.js";
import {instanceFromTarget} from "./elements/target.js";
import {formDataOf as formDataOfNode} from "./form-data.js";
import {resetForm as resetFormNode} from "./form-reset.js";
import {requestSubmit as requestSubmitNode} from "./form-submit.js";
import type {CrInstance} from "./instance-types.js";

function formNode(target: unknown, method: string): CrInstance {
  const node = instanceFromTarget(target);
  if (!node || elementTag(node) !== "form") {
    throw new TypeError(`creact: ${method}() needs a <form> element (a ref to one)`);
  }

  return node;
}

function submitterNode(target: unknown, method: string): CrInstance | null {
  if (target == null) return null;

  const node = instanceFromTarget(target);
  if (!node) throw new TypeError(`creact: ${method}(): the submitter must be an element`);

  return node;
}

export function formDataOf(form: unknown, submitter?: unknown): CrFormData {
  const data = formDataOfNode(formNode(form, "formDataOf"), submitterNode(submitter, "formDataOf"));

  return data as CrFormData;
}

export function requestSubmit(form: unknown, submitter?: unknown): boolean {
  return requestSubmitNode(formNode(form, "requestSubmit"), submitterNode(submitter, "requestSubmit"));
}

export function resetForm(form: unknown): void {
  resetFormNode(formNode(form, "resetForm"));
}
