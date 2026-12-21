import type {Declaration} from "lightningcss";

import {asArray, asObject} from "../values/lcss.js";
import type {CrVarItems} from "./types.js";

export function emptyVarItems(): CrVarItems {
  return {
    initial: new Map(),
    inherited: {root: [], body: []},
    universal: [],
    byKey: new Map(),
    local: new Set(),
  };
}

export function customPropertyName(declaration: Declaration): string | null {
  if (declaration.property !== "custom") return null;

  const name: unknown = declaration.value?.name;

  return typeof name === "string" && name.startsWith("--") ? name : null;
}

function collectVarNames(tokens: readonly unknown[], out: Set<string>): void {
  for (const token of tokens) {
    const node = asObject(token);
    const inner = asObject(node?.value);
    if (node == null || inner == null) continue;

    const ident = node.type === "var" ? asObject(inner.name)?.ident : undefined;
    if (typeof ident === "string") out.add(ident);

    for (const nested of Object.values(inner)) {
      const list = asArray(nested);
      if (list) collectVarNames(list, out);
    }
  }
}

export function varNamesIn(tokens: readonly unknown[]): Set<string> {
  const out = new Set<string>();
  collectVarNames(tokens, out);

  return out;
}

export function declarationTokens(declaration: Declaration): readonly unknown[] {
  if (declaration.property === "unparsed" || declaration.property === "custom") {
    return asArray(declaration.value?.value) ?? [];
  }

  return [];
}
