import {act} from "react";

import {isStopped} from "../../src/reconciler/input-verdict.js";
import {hostTree} from "./elements.js";
import {engine, input} from "./json-host.js";

const POINTER_AT_ORIGIN = {x: 0, y: 0, localX: 0, localY: 0, tw: 1, th: 1, button: 0};

export function parentOf(handle: number): number | null {
  for (const [parent, node] of hostTree()) if (node.children.includes(handle)) return parent;

  return null;
}

export function containerOf(handle: number): number {
  const parent = parentOf(handle);
  if (parent === null) throw new Error(`handle ${handle} has no parent`);

  return parent;
}

export function hostNodeAt(handle: number): {props: Record<string, unknown>; children: number[]} {
  const node = hostTree().get(handle);
  if (!node) throw new Error(`handle ${handle} is not live`);

  return node;
}

export function rootHandle(index = 0): number {
  const call = engine.callsOf("setRoot")[index];
  if (!call) throw new Error(`no root number ${index} was set`);

  return call.args[0] as number;
}

export function bubbleFrom(handle: number, type: string): void {
  act(() => {
    for (let current: number | null = handle; current !== null; current = parentOf(current)) {
      if (isStopped(input.send(current, {type, ...POINTER_AT_ORIGIN}))) return;
    }
  });
}
