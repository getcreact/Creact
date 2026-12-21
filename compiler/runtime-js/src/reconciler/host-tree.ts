import {elementLayer} from "../dom/element-layer.js";
import {appendChild, appendInitialChild, insertBefore, removeChild} from "./children.js";
import {needFeature} from "./features.js";
import type {CrHostInstance, CrHostParent} from "./instance-types.js";
import {createElementInstance, createTextInstance, releaseNode, resetTextContent, updateElementInstance, updateTextInstance} from "./instances.js";
import {hideNode, unhideNode} from "./node-props.js";
import {publicInstanceFor} from "./public-instance.js";
import {
  createVectorNode,
  createVectorText,
  isVectorNode,
  isVectorTag,
  markSvgChanged,
  placeVectorChild,
  removeVectorChild,
  setVectorHidden,
  updateVectorProps,
  updateVectorText,
} from "./svg/vector-host.js";
import {insertedIntoParent} from "./top-layer-root.js";
import type {CrPrimitiveType} from "./types.js";

export function createHostInstance(type: CrPrimitiveType, props: Record<string, unknown>, inSvg: boolean, fiber: unknown): CrHostInstance {
  if (inSvg || (type !== "svg" && isVectorTag(type))) return createVectorNode(type, props);

  return createElementInstance(type, props, fiber);
}

export function createHostText(text: string, inSvg: boolean): CrHostInstance {
  return inSvg ? createVectorText(text) : createTextInstance(text);
}

export function appendInitialHostChild(parent: CrHostInstance, child: CrHostInstance): void {
  if (isVectorNode(child)) placeVectorChild(parent, child, null);
  else if (!isVectorNode(parent)) appendInitialChild(parent, child);
}

export function insertHostChild(parent: CrHostParent, child: CrHostInstance, before: CrHostInstance | null): void {
  if (isVectorNode(child)) {
    placeVectorChild(parent, child, isVectorNode(before) ? before : null);

    return;
  }

  if (isVectorNode(parent)) return;

  insertedIntoParent(parent, child);
  if (before === null || isVectorNode(before)) appendChild(parent, child);
  else insertBefore(parent, child, before);
}

export function appendHostChild(parent: CrHostParent, child: CrHostInstance): void {
  insertHostChild(parent, child, null);
}

export function removeHostChild(parent: CrHostParent, child: CrHostInstance): void {
  if (isVectorNode(child)) removeVectorChild(child);
  else if (!isVectorNode(parent)) removeChild(parent, child);
}

export function updateHostProps(instance: CrHostInstance, props: Record<string, unknown>): void {
  if (isVectorNode(instance)) {
    updateVectorProps(instance, props);

    return;
  }

  updateElementInstance(instance, props);
  if (instance.svg) markSvgChanged(instance);
}

export function updateHostText(instance: CrHostInstance, text: string): void {
  if (isVectorNode(instance)) updateVectorText(instance, text);
  else updateTextInstance(instance, text);
}

export function resetHostText(instance: CrHostInstance): void {
  if (!isVectorNode(instance)) resetTextContent(instance);
}

export function hideHostInstance(instance: CrHostInstance): void {
  if (isVectorNode(instance)) setVectorHidden(instance, true);
  else hideNode(instance);
}

export function unhideHostInstance(instance: CrHostInstance): void {
  if (isVectorNode(instance)) setVectorHidden(instance, false);
  else unhideNode(instance);
}

export function publicInstanceOfHost(instance: CrHostInstance): unknown {
  if (isVectorNode(instance)) return null;

  needFeature("dom", "a ref");

  return publicInstanceFor(instance);
}

export function releaseHostInstance(instance: CrHostInstance): void {
  if (!isVectorNode(instance)) releaseNode(instance);
}

export function resetHostForm(instance: CrHostInstance): void {
  if (!isVectorNode(instance)) elementLayer.reset?.(instance);
}
