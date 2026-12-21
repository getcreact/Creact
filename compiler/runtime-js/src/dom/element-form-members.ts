import type {CrInstance} from "../reconciler/instance-types.js";
import {controlValue, isTextInput, stringOrEmpty} from "./controls.js";
import {type CrElement, elementFor, nodeOf} from "./element.js";
import {elementLayer, layerAction} from "./element-layer.js";
import {defineMembers} from "./member-definition.js";
import {ownNode, requireOwnNode} from "./own-node.js";
import {isRoot, propsOf} from "./tree.js";
import {warnOnce} from "./warn.js";

function submitterNode(submitter: unknown): CrInstance | null {
  if (submitter === undefined || submitter === null) return null;

  const node = nodeOf(submitter);
  if (!node || isRoot(node)) {
    throw new TypeError("form.requestSubmit(): the submitter must be an element");
  }

  return node;
}

const formMembers: ThisType<CrElement> = {
  get type(): string {
    const props = propsOf(this.__crNode);
    const declared = props.type;
    if (typeof declared === "string") return declared.toLowerCase();

    const local = this.localName;
    if (local === "textarea") return "textarea";

    if (local === "button") return "submit";

    if (local === "select") return props.multiple ? "select-multiple" : "select-one";

    return isTextInput(this.__crNode) || local === "input" ? "text" : "";
  },

  get value(): string {
    return controlValue(this.__crNode);
  },

  set value(_next: string) {
    warnOnce("setting element.value is ignored on native: render a controlled `value` instead");
  },

  get defaultValue(): string {
    return stringOrEmpty(propsOf(this.__crNode).defaultValue);
  },

  get checked(): boolean {
    const node = this.__crNode;
    if (!isRoot(node) && elementLayer.checked) return elementLayer.checked(node);

    const props = propsOf(node);

    return !!(props.checked ?? props.defaultChecked);
  },

  set checked(_next: boolean) {
    warnOnce("setting element.checked is ignored on native: render a controlled `checked` instead");
  },

  get selectedIndex(): number {
    const node = ownNode(this, "select");

    return node && elementLayer.selectedIndex ? elementLayer.selectedIndex(node) : -1;
  },

  set selectedIndex(_next: number) {
    warnOnce("setting element.selectedIndex is ignored on native: render a controlled `value` instead");
  },

  get options(): CrElement[] {
    const node = ownNode(this, "select");

    return node && elementLayer.options ? elementLayer.options(node).map(elementFor) : [];
  },

  get selectedOptions(): CrElement[] {
    const node = ownNode(this, "select");

    return node && elementLayer.selectedOptions ? elementLayer.selectedOptions(node).map(elementFor) : [];
  },

  get selected(): boolean {
    const node = ownNode(this, "option");

    return node && elementLayer.selected ? elementLayer.selected(node) : false;
  },

  set selected(_next: boolean) {
    warnOnce("setting option.selected is ignored on native: render a controlled `value` instead");
  },

  get open(): boolean {
    const node = ownNode(this, "dialog") ?? ownNode(this, "details");
    if (!node) return false;

    return elementLayer.open ? elementLayer.open(node) : !!node.rawProps.open;
  },

  set open(_next: boolean) {
    warnOnce("setting element.open is ignored on native: render the `open` prop or call showModal()/close()");
  },

  get returnValue(): string {
    const node = ownNode(this, "dialog");

    return node && elementLayer.returnValue ? elementLayer.returnValue(node) : "";
  },

  set returnValue(value: string) {
    const node = ownNode(this, "dialog");
    if (node) elementLayer.setReturnValue?.(node, String(value));
  },

  requestSubmit(submitter?: unknown): void {
    const node = requireOwnNode(this, "form", "requestSubmit");
    const button = submitterNode(submitter);
    layerAction("requestSubmit")?.(node, button);
  },

  get elements(): CrElement[] {
    const node = ownNode(this, "form");

    return node && elementLayer.formControls ? elementLayer.formControls(node).map(elementFor) : [];
  },
};

export default function installFormMembers(prototype: object): void {
  defineMembers(prototype, formMembers);
}
