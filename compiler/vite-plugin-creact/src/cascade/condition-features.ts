const NEGATED = "not ";

const EXCLUSIVE_FEATURES: ReadonlySet<string> = new Set([
  "prefers-color-scheme",
  "hover",
  "any-hover",
  "pointer",
  "prefers-reduced-motion",
  "prefers-contrast",
  "forced-colors",
  "prefers-reduced-transparency",
  "orientation",
]);

const BOOLEAN_FALSE_VALUE: ReadonlyMap<string, string> = new Map([
  ["hover", "none"],
  ["any-hover", "none"],
  ["pointer", "none"],
  ["any-pointer", "none"],
  ["forced-colors", "none"],
  ["prefers-reduced-motion", "no-preference"],
  ["prefers-contrast", "no-preference"],
  ["prefers-reduced-transparency", "no-preference"],
]);

export function isNegatedAtom(atom: string): boolean {
  return atom.startsWith(NEGATED);
}

export function negateAtom(atom: string): string {
  return isNegatedAtom(atom) ? atom.slice(NEGATED.length) : NEGATED + atom;
}

function exclusiveValue(atom: string): [name: string, value: string] | null {
  const colon = atom.indexOf(": ");
  if (isNegatedAtom(atom) || colon < 0) return null;

  const name = atom.slice(0, colon);

  return EXCLUSIVE_FEATURES.has(name) ? [name, atom.slice(colon + 2)] : null;
}

function booleanState(atom: string): [name: string, holds: boolean] | null {
  const negated = isNegatedAtom(atom);
  const [name = "", value] = (negated ? atom.slice(NEGATED.length) : atom).split(": ");
  const falseValue = BOOLEAN_FALSE_VALUE.get(name);
  if (falseValue === undefined) return null;

  if (value === undefined) return [name, !negated];

  if (value === falseValue) return [name, negated];

  return negated ? null : [name, true];
}

function hasConflictingValues<T>(atoms: ReadonlySet<string>, read: (atom: string) => [name: string, value: T] | null): boolean {
  const values = new Map<string, T>();
  for (const atom of atoms) {
    const entry = read(atom);
    if (entry === null) continue;

    const [name, value] = entry;
    const seen = values.get(name);
    if (seen !== undefined && seen !== value) return true;

    values.set(name, value);
  }

  return false;
}

function negationContradicts(atoms: ReadonlySet<string>): boolean {
  for (const atom of atoms) if (atoms.has(negateAtom(atom))) return true;

  return false;
}

export function featuresContradict(atoms: ReadonlySet<string>): boolean {
  return negationContradicts(atoms) || hasConflictingValues(atoms, exclusiveValue) || hasConflictingValues(atoms, booleanState);
}
