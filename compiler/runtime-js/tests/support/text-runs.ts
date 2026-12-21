import {beforeEach} from "bun:test";
import {createElement, type ReactNode} from "react";

import {invalidateStyleCache} from "../../src/reconciler/style/invalidation.js";
import {hostTree} from "./elements.js";
import {hostGlobals} from "./globals.js";
import {engine} from "./json-host.js";
import {registeredNodes} from "../../src/reconciler/node-registry.js";

const TEXT_TAGS: Readonly<Record<string, string>> = {span: "text", p: "text", b: "text", em: "text"};

const TEXT_STYLES = {
  bold: {fontWeight: 700, _rank: 1},
  ".note .em": {color: "#ff0000", _rank: 2, _target: "em", _when: {up: [{classes: ["note"]}]}},
  em: {fontStyle: "italic", _rank: 1},
  "link:hover": {color: "#00ff00"},
  link: {cursor: "pointer", _rank: 1},
};

export function installTextStylesPerTest(): void {
  beforeEach(() => {
    hostGlobals.__cr_styles = TEXT_STYLES;
    invalidateStyleCache();
  });
}

export function html(tag: string, props: Record<string, unknown>, ...children: ReactNode[]): ReactNode {
  return createElement(TEXT_TAGS[tag] ?? "box", {__crTag: tag, ...props}, ...children);
}

export function handleById(id: string): number {
  for (const node of registeredNodes()) if (node.rawProps.id === id) return node.hostHandle;

  throw new Error(`no node ${id}`);
}

export function hostNode(handle: number): {props: Record<string, unknown>; children: number[]} {
  const node = hostTree().get(handle);
  if (!node) throw new Error(`handle ${handle} is not live`);

  return node;
}

export function runsOf(handle: number): number[][] {
  const raw = String(hostNode(handle).props.textRuns ?? "");
  if (!raw) return [];

  const numbers = raw.split(",").map(Number);
  const runs: number[][] = [];
  for (let i = 0; i < numbers.length; i += 4) runs.push(numbers.slice(i, i + 4));

  return runs;
}

export function rootChildHandle(): number {
  const rootHandle = engine.callsOf("setRoot")[0]?.args[0] as number;
  const [first] = hostNode(rootHandle).children;
  if (first === undefined) throw new Error("the root has no child");

  return first;
}

export function rootChildNode(): {type: string; props: Record<string, unknown>; children: number[]} {
  const node = hostTree().get(rootChildHandle());
  if (!node) throw new Error("the root child is not live");

  return node;
}
