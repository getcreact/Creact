import type {CrInstance} from "./instance-types.js";

const nodesByHandle = new Map<number, CrInstance>();

const forgetHooks: ((node: CrInstance) => void)[] = [];

export function onNodeForgotten(hook: (node: CrInstance) => void): void {
  if (!forgetHooks.includes(hook)) forgetHooks.push(hook);
}

export function registerNode(node: CrInstance): void {
  nodesByHandle.set(node.hostHandle, node);
}

export function nodeForHandle(handle: number): CrInstance | undefined {
  return nodesByHandle.get(handle);
}

export function forgetNode(node: CrInstance): void {
  if (nodesByHandle.get(node.hostHandle) === node) nodesByHandle.delete(node.hostHandle);

  for (const hook of forgetHooks) hook(node);
}

export function registeredNodes(): IterableIterator<CrInstance> {
  return nodesByHandle.values();
}

export function registeredNodeCount(): number {
  return nodesByHandle.size;
}

export function clearNodeRegistry(): void {
  nodesByHandle.clear();
}
