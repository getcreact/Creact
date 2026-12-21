import {findElements} from "../dom/tree.js";
import {elementById, hostAncestorWithTag, hostParentOf} from "./elements/element-tree.js";
import {elementTag, reactPropsOf} from "./elements/element-record.js";
import {FORM_CONTROL_TAGS, inputTypeOf} from "./elements/tags.js";
import type {CrInstance} from "./instance-types.js";
import {registeredNodes} from "./node-registry.js";

function isFormControl(node: CrInstance): boolean {
  return FORM_CONTROL_TAGS.has(elementTag(node) ?? "");
}

export function formOf(node: CrInstance): CrInstance | null {
  const formId = reactPropsOf(node).form;
  if (typeof formId === "string") {
    const owner = elementById(formId);

    return owner && elementTag(owner) === "form" ? owner : null;
  }

  return hostAncestorWithTag(node, "form");
}

function isOwnedBy(node: CrInstance, form: CrInstance): boolean {
  return isFormControl(node) && formOf(node) === form;
}

export function formControls(form: CrInstance): CrInstance[] {
  const controls = findElements(form.children, (node) => isOwnedBy(node, form), false);
  const id = reactPropsOf(form).id;
  if (typeof id !== "string") return controls;

  for (const node of registeredNodes()) {
    if (reactPropsOf(node).form === id && isOwnedBy(node, form) && !controls.includes(node)) controls.push(node);
  }

  return controls;
}

export function descendantControls(node: CrInstance): CrInstance[] {
  return findElements(node.children, isFormControl, false);
}

function pathFromRoot(node: CrInstance): number[] {
  const path: number[] = [];
  for (let step: CrInstance | null = node; step?.parent; step = hostParentOf(step)) {
    path.push(step.parent.children.indexOf(step));
  }

  return path.reverse();
}

function treeOrder(first: CrInstance, second: CrInstance): number {
  const firstPath = pathFromRoot(first);
  const secondPath = pathFromRoot(second);
  const shared = Math.min(firstPath.length, secondPath.length);
  for (let depth = 0; depth < shared; depth++) {
    const difference = (firstPath[depth] ?? 0) - (secondPath[depth] ?? 0);
    if (difference !== 0) return difference;
  }

  return firstPath.length - secondPath.length;
}

export function radioGroup(radio: CrInstance): CrInstance[] {
  const name = reactPropsOf(radio).name;
  if (typeof name !== "string" || name === "") return [radio];

  const form = formOf(radio);
  const group: CrInstance[] = [];
  for (const node of registeredNodes()) {
    const props = reactPropsOf(node);
    if (elementTag(node) !== "input" || inputTypeOf(props) !== "radio") continue;

    if (props.name === name && formOf(node) === form) group.push(node);
  }

  return group.sort(treeOrder);
}
