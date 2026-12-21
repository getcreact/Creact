import type {CrValidityState} from "../reconciler/validity-types.js";
import type {CrElement} from "./element.js";
import {elementLayer, layerAction} from "./element-layer.js";
import {defineMembers} from "./member-definition.js";
import {isRoot} from "./tree.js";

const validityMembers: ThisType<CrElement> = {
  get validity(): CrValidityState | undefined {
    const node = this.__crNode;

    return isRoot(node) ? undefined : elementLayer.validity?.(node);
  },

  get validationMessage(): string {
    const node = this.__crNode;

    return isRoot(node) ? "" : (elementLayer.validationMessage?.(node) ?? "");
  },

  get willValidate(): boolean {
    const node = this.__crNode;

    return !isRoot(node) && !!elementLayer.willValidate?.(node);
  },

  checkValidity(): boolean {
    const node = this.__crNode;

    return isRoot(node) || (elementLayer.checkValidity?.(node) ?? true);
  },

  reportValidity(): boolean {
    const node = this.__crNode;

    return isRoot(node) || (elementLayer.reportValidity?.(node) ?? true);
  },

  setCustomValidity(message: string): void {
    const node = this.__crNode;
    if (!isRoot(node)) layerAction("setCustomValidity")?.(node, String(message));
  },
};

export default function installValidityMembers(prototype: object): void {
  defineMembers(prototype, validityMembers);
}
