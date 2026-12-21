import {isCustomPropertyName, stripCustomPropertyPrefix} from "./custom-property.js";
import {elementVarNames} from "./style-tables.js";
import type {CrStyleNode, CrStyleObject} from "./types.js";
import {type CrVarLookup, type CrVarValues, containsVarCall, substituteVars} from "./vars.js";

interface CrVarScope {
  readonly visible: CrVarValues;
  readonly passedDown: CrVarValues;
}

const NO_VARS: CrVarValues = new Map();

let scopes = new WeakMap<CrStyleNode, CrVarScope>();

export function clearVarScopes(): void {
  scopes = new WeakMap();
}

function inheritedVars(node: CrStyleNode | null): CrVarValues {
  for (let n = node; n; n = n.parent) {
    const scope = scopes.get(n);
    if (scope) return scope.passedDown;
  }

  return NO_VARS;
}

export function varScopeOf(node: CrStyleNode): CrVarScope | undefined {
  return scopes.get(node);
}

export function collectDefinitions(layers: readonly (CrStyleObject | null | undefined)[]): Map<string, string> | null {
  let defs: Map<string, string> | null = null;
  for (const layer of layers) {
    if (!layer) continue;

    for (const key in layer) {
      const value = layer[key];
      if (!isCustomPropertyName(key) || value == null) continue;

      defs ??= new Map();
      defs.set(stripCustomPropertyPrefix(key), String(value));
    }
  }

  return defs;
}

class ScopeBuilder implements CrVarLookup {
  private readonly resolved = new Map<string, string | null>();

  private readonly resolving = new Set<string>();

  constructor(
    private readonly inherited: CrVarValues,
    private readonly defs: ReadonlyMap<string, string>,
  ) {}

  has(name: string): boolean {
    return this.defs.has(name) || this.inherited.has(name);
  }

  get(name: string): string | null | undefined {
    return this.defs.has(name) ? this.resolve(name) : this.inherited.get(name);
  }

  build(): Map<string, string | null> {
    const visible = new Map(this.inherited);
    for (const name of this.defs.keys()) visible.set(name, this.resolve(name));

    return visible;
  }

  private resolve(name: string): string | null {
    const known = this.resolved.get(name);
    if (known !== undefined) return known;

    const raw = this.defs.get(name);
    if (raw === undefined || this.resolving.has(name)) return null;

    this.resolving.add(name);
    const value = containsVarCall(raw) ? substituteVars(raw, this) : raw;
    this.resolving.delete(name);
    this.resolved.set(name, value);

    return value;
  }
}

function withoutLocal(visible: CrVarValues): CrVarValues {
  const local = elementVarNames().local;
  if (local.size === 0) return visible;

  const out = new Map(visible);
  for (const name of local) out.delete(name);

  return out;
}

function sameValues(a: CrVarValues, b: CrVarValues): boolean {
  if (a.size !== b.size) return false;

  for (const [name, value] of a) if (b.get(name) !== value || !b.has(name)) return false;

  return true;
}

function reuse(previous: CrVarScope | undefined, visible: CrVarValues): CrVarScope {
  if (previous && sameValues(previous.visible, visible)) return previous;

  return {visible, passedDown: withoutLocal(visible)};
}

export function forgetElementScope(node: CrStyleNode): void {
  scopes.delete(node);
}

export function elementScope(node: CrStyleNode | null, defs: ReadonlyMap<string, string> | null): CrVarValues {
  if (!defs) {
    if (node) scopes.delete(node);

    return inheritedVars(node?.parent ?? null);
  }

  const inherited = inheritedVars(node?.parent ?? null);

  const visible = new ScopeBuilder(inherited, defs).build();
  if (!node) return visible;

  const scope = reuse(scopes.get(node), visible);
  scopes.set(node, scope);

  return scope.visible;
}
