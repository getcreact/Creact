import {registeredNodes} from "../../src/reconciler/node-registry.js";

export function handleById(id: string): number {
  for (const node of registeredNodes()) {
    if (node.rawProps.id === id) return node.hostHandle;
  }

  throw new Error(`no node with id ${id}`);
}
