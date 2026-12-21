import {act} from "react";

import {isStopped} from "../../src/reconciler/input-verdict.js";
import type {CrInstance} from "../../src/reconciler/instance-types.js";
import {engine, input} from "./json-host.js";
import {replayTree} from "./model-tree.js";
import {registeredNodes} from "../../src/reconciler/node-registry.js";

export function nodeById(id: string): CrInstance {
  for (const node of registeredNodes()) {
    if (node.rawProps.id === id || node.rawProps.testID === id) return node;
  }

  throw new Error(`no element with id ${id}`);
}

export function nodesByTag(tag: string): CrInstance[] {
  return [...registeredNodes()].filter((n) => n.rawProps.__crTag === tag);
}

export function nodeByTag(tag: string): CrInstance {
  const [node] = nodesByTag(tag);
  if (!node) throw new Error(`no element with tag ${tag}`);

  return node;
}

export function hostProps(handle: number): Record<string, unknown> {
  const node = replayTree(engine).get(handle);
  if (!node) throw new Error(`handle ${handle} is not live`);

  return node.props;
}

export function hostTree(): Map<number, {type: string; props: Record<string, unknown>; children: number[]}> {
  return replayTree(engine);
}

export function handleOf(key: string, value: unknown): number {
  for (const [handle, node] of hostTree()) if (node.props[key] === value) return handle;

  throw new Error(`no live node has ${key}=${String(value)}`);
}

export function send(handle: number, event: Record<string, unknown>): boolean | number | undefined {
  let verdict: boolean | number | undefined;
  act(() => {
    verdict = input.send(handle, event);
  });

  return verdict;
}

const POINTER = {x: 0, y: 0, localX: 0, localY: 0, tw: 1, th: 1, button: 0};

export function dispatch(node: CrInstance, event: Record<string, unknown>): number {
  let verdict = 0;
  act(() => {
    for (let n: CrInstance | null = node; n; n = n.parent && "kind" in n.parent ? n.parent : null) {
      verdict = Number(input.send(n.hostHandle, event) ?? 0);
      if (isStopped(verdict)) return;
    }
  });

  return verdict;
}

export function pointer(node: CrInstance, type: string, extra: Record<string, unknown> = {}): number {
  return dispatch(node, {...POINTER, type, ...extra});
}

export function click(node: CrInstance, extra: Record<string, unknown> = {}): void {
  for (const type of ["pointerDown", "pointerUp", "click"]) pointer(node, type, extra);
}

export function key(node: CrInstance, keyName: string, extra: Record<string, unknown> = {}): number {
  let verdict = 0;
  act(() => {
    verdict = Number(input.send(node.hostHandle, {type: "keyDown", key: keyName, code: keyName, ...extra}) ?? 0);
  });

  return verdict;
}

export function typeInto(node: CrInstance, value: string): void {
  act(() => {
    input.send(node.hostHandle, {type: "change", value});
  });
}
