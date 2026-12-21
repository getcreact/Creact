import {isInclusiveAncestor} from "../../dom/tree.js";
import setFocus from "../../native-api/focus.js";
import type {CrInstance} from "../instance-types.js";
import {nodeForHandle} from "../node-registry.js";
import {currentFocusHandle} from "../pseudo-state.js";
import type {CrNodeHandle} from "../types.js";
import {elementState, elementTag, reactPropsOf} from "./element-record.js";

function isDisabled(node: CrInstance): boolean {
  const disabled = node.rawProps.disabled;

  return disabled != null && disabled !== false;
}

function isFocusable(node: CrInstance): boolean {
  if (node.kind !== "element" || isDisabled(node)) return false;

  const props = node.rawProps;
  if (typeof props.tabIndex === "number") return props.tabIndex >= 0;

  if (node.type === "textinput" || props.role === "button") return true;

  return typeof props.href === "string" && props.href.length > 0;
}

function isAutoFocusTarget(node: CrInstance): boolean {
  return !!reactPropsOf(node).autoFocus && !isDisabled(node);
}

function isShown(node: CrInstance): boolean {
  if (node.hidden) return false;

  const style = node.rawProps.style as {display?: unknown} | null | undefined;
  if (style && style.display === "none") return false;

  return elementTag(node) !== "dialog" || elementState(node).open === true;
}

function findInside(root: CrInstance, test: (node: CrInstance) => boolean): CrInstance | null {
  for (const child of root.children) {
    if (child.kind !== "element" || !isShown(child)) continue;

    if (test(child)) return child;

    const inner = findInside(child, test);
    if (inner) return inner;
  }

  return null;
}

export function focusDialog(dialog: CrInstance): void {
  const target = findInside(dialog, isAutoFocusTarget) ?? findInside(dialog, isFocusable) ?? dialog;
  setFocus(target.hostHandle as CrNodeHandle);
}

function focusLeftDialog(dialog: CrInstance): boolean {
  const focused = currentFocusHandle();
  const focusedNode = focused === null ? undefined : nodeForHandle(focused);

  return focusedNode !== undefined && !isInclusiveAncestor(dialog, focusedNode);
}

export function restoreFocusAfterDialog(dialog: CrInstance, handle: number, wasModal: boolean): void {
  if (!wasModal && focusLeftDialog(dialog)) return;

  if (nodeForHandle(handle)) setFocus(handle as CrNodeHandle);
}
