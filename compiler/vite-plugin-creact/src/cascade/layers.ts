import {getOrInsert} from "../maps.js";

export const UNLAYERED = "";

const SEPARATOR = "\u001f";

interface CrLayerNode {
  children: Map<string, CrLayerNode>;
}

function emptyLayer(): CrLayerNode {
  return {children: new Map()};
}

function register(root: CrLayerNode, path: string): void {
  let node = root;
  for (const part of path.split(SEPARATOR)) node = getOrInsert(node.children, part, emptyLayer);
}

function assignRanks(node: CrLayerNode, path: string, ranks: Map<string, number>): void {
  for (const [name, child] of node.children) {
    assignRanks(child, joinLayer(path, name), ranks);
  }

  ranks.set(path, ranks.size);
}

export function joinLayer(parent: string, name: string): string {
  return parent === UNLAYERED ? name : `${parent}${SEPARATOR}${name}`;
}

export function rankLayers(appearances: readonly string[]): ReadonlyMap<string, number> {
  const root = emptyLayer();
  for (const path of appearances) {
    if (path !== UNLAYERED) register(root, path);
  }

  const ranks = new Map<string, number>();
  assignRanks(root, UNLAYERED, ranks);

  return ranks;
}
