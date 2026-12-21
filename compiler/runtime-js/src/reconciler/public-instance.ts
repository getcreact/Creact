import type {CrParent, CrPublicInstances} from "./instance-types.js";

const HANDLES: CrPublicInstances = {
  forNode: (node) => node.hostHandle,
  nodeOf: () => null,
};

let instances = HANDLES;

export function setPublicInstances(next: CrPublicInstances | null): void {
  instances = next ?? HANDLES;
}

export function publicInstanceFor(node: CrParent): unknown {
  return instances.forNode(node);
}

export function nodeOfPublicInstance(value: unknown): CrParent | null {
  return instances.nodeOf(value);
}
