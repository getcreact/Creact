import {reportMissingFeature} from "../features.js";
import {isCustomPropertyName, stripCustomPropertyPrefix} from "./custom-property.js";
import {isVarNameChar, skipSpaces} from "./text-scan.js";

const MAX_VAR_NESTING = 8;

const VAR_CALL_OPEN = "var(";

export interface CrVarLookup {
  has(name: string): boolean;

  get(name: string): string | null | undefined;
}

export type CrVarValues = ReadonlyMap<string, string | null>;

interface CrVarCall {
  name: string;
  fallback: string | null;
  end: number;
}

type CrSystemVars = (name: string) => string | undefined;

const SYSTEM_VAR_NAME = /^creact-(?:sys|env)-/;

let cachedVars: Record<string, string> | null = null;

let systemVars: CrSystemVars | null = null;

export function setSystemVars(next: CrSystemVars | null): void {
  systemVars = next;
}

function systemVarValue(name: string): string | undefined {
  if (systemVars) return systemVars(name);

  if (SYSTEM_VAR_NAME.test(name)) reportMissingFeature("systemvalues", `var(--${name})`);

  return undefined;
}

function getVars(): Record<string, string> {
  cachedVars ??= globalThis.__cr_vars ?? {};

  return cachedVars;
}

export function clearVars(): void {
  cachedVars = null;
}

function lookupGlobalVar(name: string): string | undefined {
  const vars = getVars();
  if (Object.prototype.hasOwnProperty.call(vars, name)) return vars[name];

  return systemVarValue(name);
}

function lookupVar(name: string, scope: CrVarLookup | null): string | undefined {
  if (scope?.has(name)) return scope.get(name) ?? undefined;

  return lookupGlobalVar(name);
}

function scanFallbackEnd(value: string, i: number): number {
  let depth = 0;
  for (; i < value.length; i++) {
    const ch = value[i];
    if (ch === "(") depth++;

    if (ch === ")" && depth-- === 0) return i;
  }

  return i;
}

function parseVarCall(value: string, start: number): CrVarCall | null {
  if (!value.startsWith(VAR_CALL_OPEN, start)) return null;

  let i = skipSpaces(value, start + VAR_CALL_OPEN.length);
  const nameStart = i;
  while (i < value.length && isVarNameChar(value.charCodeAt(i))) i++;
  const token = value.slice(nameStart, i);
  const name = stripCustomPropertyPrefix(token);
  if (!isCustomPropertyName(token) || name.length === 0) return null;

  i = skipSpaces(value, i);
  let fallback: string | null = null;
  if (value[i] === ",") {
    const fallbackStart = skipSpaces(value, i + 1);
    i = scanFallbackEnd(value, fallbackStart);
    fallback = value.slice(fallbackStart, i).trim();
  }

  i = skipSpaces(value, i);
  if (value[i] !== ")") return null;

  return {name, fallback, end: i + 1};
}

function substituteAt(value: string, nesting: number, scope: CrVarLookup | null): string | null {
  if (nesting > MAX_VAR_NESTING) return null;

  let out = "";
  let from = 0;
  for (;;) {
    const at = value.indexOf(VAR_CALL_OPEN, from);
    if (at < 0) return out + value.slice(from);

    const call = parseVarCall(value, at);
    if (!call) return out + value.slice(from);

    const replacement = lookupVar(call.name, scope) ?? call.fallback;
    if (replacement == null) return null;

    const resolved = substituteAt(replacement, nesting + 1, scope);
    if (resolved === null) return null;

    out += value.slice(from, at) + resolved;
    from = call.end;
  }
}

export function containsVarCall(value: string): boolean {
  return value.includes(VAR_CALL_OPEN);
}

export function substituteVars(value: string, scope: CrVarLookup | null = null): string | null {
  return substituteAt(value, 0, scope);
}

export function varNamesIn(value: string): string[] {
  const names: string[] = [];
  for (let at = value.indexOf(VAR_CALL_OPEN); at >= 0; at = value.indexOf(VAR_CALL_OPEN, at + 1)) {
    const call = parseVarCall(value, at);
    if (call) names.push(call.name);
  }

  return names;
}
