import type {CrWebNode} from "../engine/types.js";

export function ancestryOf(leaf: CrWebNode | null): CrWebNode[] {
  const path: CrWebNode[] = [];
  for (let node = leaf; node; node = node.parent) path.push(node);

  return path;
}

export function sharedAncestor(first: CrWebNode, second: CrWebNode): CrWebNode | null {
  const secondPath = ancestryOf(second);
  for (let node: CrWebNode | null = first; node; node = node.parent) {
    if (secondPath.includes(node)) return node;
  }

  return null;
}

export function samePath(first: readonly CrWebNode[], second: readonly CrWebNode[]): boolean {
  return first.length === second.length && first.every((node, index) => node === second[index]);
}

export function pathUntil(from: CrWebNode, stopAt: readonly CrWebNode[]): CrWebNode[] {
  const path: CrWebNode[] = [];
  for (let node: CrWebNode | null = from; node && !stopAt.includes(node); node = node.parent) path.push(node);

  return path;
}

export function isDisabled(node: CrWebNode): boolean {
  for (let current: CrWebNode | null = node; current; current = current.parent) {
    if (current.props.disabled === true) return true;
  }

  return false;
}
