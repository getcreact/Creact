import {act} from "react";

import type {CrElement} from "../../src/dom/element.js";
import {send} from "./elements.js";
import {registeredNodes} from "../../src/reconciler/node-registry.js";

export interface CrElementRef {
  current: CrElement | null;
}

export function elementRef(): CrElementRef {
  return {current: null};
}

export function attached(ref: CrElementRef): CrElement {
  if (!ref.current) throw new Error("the ref is not attached to an element");

  return ref.current;
}

export function backdropHandleOrNull(): number | null {
  for (const node of registeredNodes()) {
    if (node.rawProps.__crTag === "cr-backdrop") return node.hostHandle;
  }

  return null;
}

export function backdropHandle(): number {
  const handle = backdropHandleOrNull();
  if (handle === null) throw new Error("no backdrop is mounted");

  return handle;
}

export function clickHandle(handle: number): void {
  send(handle, {type: "click", x: 0, y: 0, localX: 0, localY: 0, tw: 1, th: 1, button: 0});
}

export function pressEscape(handle: number): void {
  send(handle, {type: "keyDown", key: "Escape", code: "Escape"});
}

export async function settle(): Promise<void> {
  await act(async () => {});
}
