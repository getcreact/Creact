import {tagOf} from "./element-tag.js";
import type {CrMatchNode} from "./types.js";

interface CrPositionTable {
  readonly length: number;
  readonly elements: readonly CrMatchNode[];
  readonly index: ReadonlyMap<CrMatchNode, number>;
  readonly typeIndex: ReadonlyMap<CrMatchNode, number>;
  readonly typeCount: ReadonlyMap<string | undefined, number>;
}

const tables = new WeakMap<readonly CrMatchNode[], CrPositionTable>();

export function forgetSiblingPositions(siblings: readonly CrMatchNode[]): void {
  tables.delete(siblings);
}

function typeKeyOf(n: CrMatchNode): string | undefined {
  return tagOf(n) ?? n.type;
}

function buildTable(siblings: readonly CrMatchNode[]): CrPositionTable {
  const elements: CrMatchNode[] = [];
  const index = new Map<CrMatchNode, number>();
  const typeIndex = new Map<CrMatchNode, number>();
  const typeCount = new Map<string | undefined, number>();
  for (const n of siblings) {
    if (n.kind === "text") continue;

    index.set(n, elements.length);
    elements.push(n);
    const key = typeKeyOf(n);
    const count = typeCount.get(key) ?? 0;
    typeIndex.set(n, count);
    typeCount.set(key, count + 1);
  }

  return {length: siblings.length, elements, index, typeIndex, typeCount};
}

function tableOf(siblings: readonly CrMatchNode[]): CrPositionTable {
  let table = tables.get(siblings);
  if (table === undefined || table.length !== siblings.length) {
    table = buildTable(siblings);
    tables.set(siblings, table);
  }

  return table;
}

export function elementSiblings(siblings: readonly CrMatchNode[]): readonly CrMatchNode[] {
  return tableOf(siblings).elements;
}

export function elementIndexOf(n: CrMatchNode, siblings: readonly CrMatchNode[]): number {
  return tableOf(siblings).index.get(n) ?? -1;
}

export function positionAmongSiblings(n: CrMatchNode, siblings: readonly CrMatchNode[], ofType: boolean, fromEnd: boolean): number {
  const table = tableOf(siblings);
  const at = (ofType ? table.typeIndex : table.index).get(n);
  if (at === undefined) return 0;

  const total = ofType ? (table.typeCount.get(typeKeyOf(n)) ?? 0) : table.elements.length;

  return fromEnd ? total - at : at + 1;
}
