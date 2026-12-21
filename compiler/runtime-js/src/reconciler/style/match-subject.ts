import type {CrMatchNode, CrMatchSubject, CrProps} from "./types.js";

const NO_PROPS: CrProps = Object.freeze({});

export const NO_NODES: readonly CrMatchNode[] = Object.freeze([]);

export function propsOf(n: CrMatchNode): CrProps {
  return n.rawProps ?? NO_PROPS;
}

export function selfOf(n: CrMatchSubject): CrMatchNode {
  return n.node ?? n;
}

export function isElement(n: CrMatchNode): boolean {
  return n.kind !== "text";
}
