import {handleOf} from "../dom/handle.js";
import {native} from "../dom/native.js";
import type {CrOptionalNodeRef, CrScrollDelta} from "./types.js";

type CrScrollMetric = "getScrollX" | "getScrollY" | "getContentWidth" | "getContentHeight" | "getViewportWidth" | "getViewportHeight";

function metric(node: CrOptionalNodeRef, name: CrScrollMetric): number {
  if (!node) return 0;

  return native()?.[name](handleOf(node)) ?? 0;
}

function overflow(content: number, viewport: number): number {
  return Math.max(0, content - viewport);
}

export function scrollBy(node: CrOptionalNodeRef, delta: CrScrollDelta): void {
  if (!node) return;

  if (typeof delta === "number") native()?.scrollBy(handleOf(node), delta);
  else native()?.scrollBy(handleOf(node), delta.y ?? 0, delta.x ?? 0);
}

export function scrollTo(node: CrOptionalNodeRef, position: CrScrollDelta): void {
  if (!node) return;

  if (typeof position === "number") native()?.scrollTo(handleOf(node), position);
  else native()?.scrollTo(handleOf(node), position.y, position.x);
}

export function getScrollX(node: CrOptionalNodeRef): number {
  return metric(node, "getScrollX");
}

export function getScrollY(node: CrOptionalNodeRef): number {
  return metric(node, "getScrollY");
}

export function getContentWidth(node: CrOptionalNodeRef): number {
  return metric(node, "getContentWidth");
}

export function getContentHeight(node: CrOptionalNodeRef): number {
  return metric(node, "getContentHeight");
}

export function getViewportWidth(node: CrOptionalNodeRef): number {
  return metric(node, "getViewportWidth");
}

export function getViewportHeight(node: CrOptionalNodeRef): number {
  return metric(node, "getViewportHeight");
}

export function getMaxScroll(node: CrOptionalNodeRef): number {
  return overflow(getContentHeight(node), getViewportHeight(node));
}

export function getMaxScrollX(node: CrOptionalNodeRef): number {
  return overflow(getContentWidth(node), getViewportWidth(node));
}
