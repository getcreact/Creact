import {nodeForHandle} from "../reconciler/node-registry.js";
import {dispatchElementEvent} from "./listener-dispatch.js";
import {native} from "./native.js";
import {syncSubscription} from "./routed-events.js";
import {domNodeForHandle} from "./tree.js";

export const PRIMARY_POINTER = 1;

const captures = new Map<number, number>();

function hasNativeCapture(): boolean {
  return typeof native()?.setPointerCapture === "function";
}

function announceLostCapture(handle: number): void {
  const node = domNodeForHandle(handle);
  if (node) dispatchElementEvent(node, {type: "lostpointercapture", bubbles: true});
}

export function setCapture(handle: number, pointerId: number): void {
  if (!nodeForHandle(handle)) return;

  if (native()?.setPointerCapture?.(handle, pointerId) === false) return;

  captures.set(pointerId, handle);
  syncSubscription();
}

export function releaseCapture(handle: number, pointerId: number): void {
  if (captures.get(pointerId) !== handle) return;

  captures.delete(pointerId);
  if (hasNativeCapture()) native()?.releasePointerCapture?.(handle, pointerId);
  else announceLostCapture(handle);

  syncSubscription();
}

export function hasCapture(handle: number, pointerId: number): boolean {
  return captures.get(pointerId) === handle;
}

export function capturedHandle(pointerId: number): number | undefined {
  return captures.get(pointerId);
}

export function hasCaptures(): boolean {
  return captures.size > 0;
}

export function forgetCapture(pointerId: number): void {
  if (captures.delete(pointerId)) syncSubscription();
}

export function releaseCapturesOf(pointerId: number): void {
  if (hasNativeCapture()) {
    forgetCapture(pointerId);

    return;
  }

  const handle = captures.get(pointerId);
  if (handle !== undefined) releaseCapture(handle, pointerId);

  if (pointerId !== PRIMARY_POINTER) return;

  for (const [otherPointer, otherHandle] of [...captures]) releaseCapture(otherHandle, otherPointer);
}

export function forgetCapturesOn(handle: number): boolean {
  let forgot = false;
  for (const [pointerId, captured] of [...captures]) {
    if (captured !== handle) continue;

    captures.delete(pointerId);
    forgot = true;
  }

  return forgot;
}

export function clearCaptures(): void {
  captures.clear();
}
