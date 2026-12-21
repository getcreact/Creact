import type {CrInstance, CrParent, CrRootContainer} from "../reconciler/instance-types.js";
import {nodeForHandle, registeredNodeCount, registeredNodes} from "../reconciler/node-registry.js";

export type CrDomNode = CrInstance | CrRootContainer;

export function isRoot(node: CrParent | null | undefined): node is CrRootContainer {
  return !!node && (node as CrRootContainer).isRoot === true;
}

const NO_PROPS: Readonly<Record<string, unknown>> = Object.freeze({});

export function propsOf(node: CrDomNode): Readonly<Record<string, unknown>> {
  return isRoot(node) ? NO_PROPS : node.rawProps;
}

export function isLive(node: CrDomNode): boolean {
  return isRoot(node) || nodeForHandle(node.hostHandle) === node;
}

export function isConnected(node: CrDomNode): boolean {
  if (!isLive(node)) return false;

  let top: CrParent = node;
  while (top.parent) top = top.parent;

  return isRoot(top);
}

export function isInclusiveAncestor(ancestor: CrDomNode, node: CrDomNode | null): boolean {
  for (let n: CrParent | null = node; n; n = n.parent) if (n === ancestor) return true;

  return false;
}

function isElementNode(node: CrInstance): boolean {
  return node.kind === "element";
}

export function elementChildren(node: CrDomNode): CrInstance[] {
  return node.children.filter(isElementNode);
}

export function elementSibling(node: CrDomNode, step: 1 | -1): CrInstance | null {
  if (isRoot(node) || !node.parent) return null;

  const siblings = elementChildren(node.parent);

  return siblings[siblings.indexOf(node) + step] ?? null;
}

function isTextPart(part: unknown): boolean {
  return typeof part === "string" || typeof part === "number";
}

export function textOf(node: CrDomNode): string {
  if (isRoot(node) || node.children.length > 0) return node.children.map(textOf).join("");

  const own = node.rawProps.children ?? node.rawProps.text;
  if (isTextPart(own)) return String(own);

  return Array.isArray(own) ? own.filter(isTextPart).join("") : "";
}

export function findElements(nodes: readonly CrInstance[], test: (node: CrInstance) => boolean, first: boolean): CrInstance[] {
  const out: CrInstance[] = [];
  const walk = (list: readonly CrInstance[]): boolean => {
    for (const node of list) {
      if (!isElementNode(node)) continue;

      if (test(node)) {
        out.push(node);
        if (first) return true;
      }

      if (walk(node.children)) return true;
    }

    return false;
  };
  walk(nodes);

  return out;
}

let rootCache: {readonly count: number; readonly roots: CrRootContainer[]} | null = null;

function cachedRoots(count: number): CrRootContainer[] | null {
  if (!rootCache || rootCache.count !== count) return null;

  return rootCache.roots.every((r) => r.children.length > 0) ? rootCache.roots : null;
}

export function rootContainers(): CrRootContainer[] {
  const count = registeredNodeCount();
  const cached = cachedRoots(count);
  if (cached) return cached;

  const roots = new Set<CrRootContainer>();
  const seen = new Set<CrParent>();
  for (const node of registeredNodes()) {
    let p: CrParent | null = node;
    while (p && !isRoot(p) && !seen.has(p)) {
      seen.add(p);
      p = p.parent;
    }

    if (isRoot(p)) roots.add(p);
  }

  rootCache = {count, roots: [...roots]};

  return rootCache.roots;
}

export function domNodeForHandle(handle: number): CrDomNode | null {
  return nodeForHandle(handle) ?? rootContainers().find((root) => root.hostHandle === handle) ?? null;
}
