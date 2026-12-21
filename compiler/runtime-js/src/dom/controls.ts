import type {CrNativeTextSelection} from "../native-api/types.js";
import type {CrInstance} from "../reconciler/instance-types.js";
import {isTextInputType} from "../reconciler/style/input-types.js";
import {elementLayer} from "./element-layer.js";
import {clamp} from "./geometry.js";
import {native} from "./native.js";
import {type CrDomNode, isRoot, propsOf} from "./tree.js";
import {warnOnce} from "./warn.js";

export function isTextInput(node: CrDomNode): node is CrInstance {
  if (isRoot(node) || node.type !== "textinput") return false;

  return isTextInputType(node.rawProps.type);
}

export function stringOrEmpty(value: unknown): string {
  return value === undefined || value === null ? "" : String(value);
}

export function controlValue(node: CrDomNode): string {
  const props = propsOf(node);
  if (isTextInput(node)) {
    const live = native()?.getTextValue?.(node.hostHandle);
    if (typeof live === "string") return live;

    if (props.value == null && props.defaultValue == null && props.text != null) return String(props.text);
  }

  if (!isRoot(node) && elementLayer.value) return elementLayer.value(node);

  return stringOrEmpty(props.value ?? props.defaultValue);
}

export function textSelection(node: CrDomNode): CrNativeTextSelection | null {
  if (!isTextInput(node)) return null;

  const live = native()?.getTextSelection?.(node.hostHandle);
  if (live) return live;

  const length = controlValue(node).length;

  return {start: length, end: length, backward: false};
}

export function selectText(node: CrDomNode, start: number, end: number, backward: boolean): void {
  if (!isTextInput(node)) return;

  const length = controlValue(node).length;
  const selectionStart = clamp(Math.trunc(Number(start) || 0), length);
  const selectionEnd = clamp(Math.trunc(Number(end) || 0), length);
  const set = native()?.setTextSelection;
  if (typeof set !== "function") {
    warnOnce("setSelectionRange() needs an engine with setTextSelection; rebuild the creact runtime");

    return;
  }

  set(node.hostHandle, Math.min(selectionStart, selectionEnd), selectionEnd, backward);
}
