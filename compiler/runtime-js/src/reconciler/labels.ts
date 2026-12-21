import {findElements, isInclusiveAncestor} from "../dom/tree.js";
import setFocus from "../native-api/focus.js";
import {activateCheckable} from "./elements/checkable.js";
import {elementById, hostParentOf, isDisabledControl} from "./elements/element-tree.js";
import {elementTag, reactPropsOf} from "./elements/element-record.js";
import {currentDispatchTarget} from "./elements/default-actions.js";
import {withDefaults} from "./elements/element-props.js";
import {registerElementBehavior} from "./elements/registry.js";
import type {CrElementBehavior} from "./elements/types.js";
import {inputTypeOf} from "./elements/tags.js";
import type {CrInstance} from "./instance-types.js";
import {nodeForHandle} from "./node-registry.js";
import {currentFocusHandle} from "./pseudo-state.js";
import type {CrNodeHandle} from "./types.js";

const LABEL_ROLE = "label";

const LABELABLE_TAGS: ReadonlySet<string> = new Set(["input", "select", "textarea", "button", "meter", "progress"]);

const INTERACTIVE_TAGS: ReadonlySet<string> = new Set(["a", "button", "input", "select", "textarea", "summary"]);

function isLabelable(node: CrInstance): boolean {
  if (node.kind !== "element") return false;

  const tag = elementTag(node);
  if (tag === undefined) return node.type === "textinput";

  return LABELABLE_TAGS.has(tag) && !(tag === "input" && inputTypeOf(reactPropsOf(node)) === "hidden");
}

function isEnabledLabelable(node: CrInstance): boolean {
  return isLabelable(node) && !isDisabledControl(node);
}

function isLabel(node: CrInstance): boolean {
  return elementTag(node) === "label" || node.rawProps.role === LABEL_ROLE || typeof node.rawProps.htmlFor === "string";
}

function labelledControl(label: CrInstance): CrInstance | null {
  const htmlFor = label.rawProps.htmlFor;
  if (typeof htmlFor === "string") return elementById(htmlFor);

  return findElements(label.children, isEnabledLabelable, true)[0] ?? null;
}

function startedOnInteractive(label: CrInstance, control: CrInstance): boolean {
  for (let node = currentDispatchTarget(); node && node !== label; node = hostParentOf(node)) {
    if (node === control) return true;

    const tag = elementTag(node);
    if (tag !== undefined && INTERACTIVE_TAGS.has(tag)) return true;
  }

  return false;
}

function focusIsOnControlIn(label: CrInstance): boolean {
  const handle = currentFocusHandle();
  const focused = handle === null ? undefined : nodeForHandle(handle);

  return !!focused && isLabelable(focused) && isInclusiveAncestor(label, focused);
}

function activate(label: CrInstance): void {
  const control = labelledControl(label);
  if (!control || isDisabledControl(control) || startedOnInteractive(label, control)) return;

  if (activateCheckable(control) || !focusIsOnControlIn(label)) {
    setFocus(control.hostHandle as CrNodeHandle);
  }
}

const everyElementBehavior: CrElementBehavior = {
  event(node, event, prevented) {
    if (event.type !== "click" || prevented || !isLabel(node)) return;

    activate(node);
  },
};

const labelBehavior: CrElementBehavior = {
  props: (props) => withDefaults(props, {role: LABEL_ROLE}),
};

export function installLabels(): void {
  registerElementBehavior("label", labelBehavior);
  registerElementBehavior("*", everyElementBehavior);
}
