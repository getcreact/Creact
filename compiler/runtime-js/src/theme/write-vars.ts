import {stripCustomPropertyPrefix} from "../reconciler/style/custom-property.js";
import {invalidateVarCache} from "../reconciler/style/invalidation.js";

function varText(value: unknown): string | null {
  if (typeof value === "string") return value;

  if (typeof value === "number" && Number.isFinite(value)) return String(value);

  return null;
}

export function normalizeVars(input: Readonly<Record<string, unknown>>): Record<string, string> {
  const normalized: Record<string, string> = {};
  for (const key in input) {
    const text = varText(input[key]);
    if (text !== null) normalized[stripCustomPropertyPrefix(key)] = text;
  }

  return normalized;
}

function notifyVarsChanged(): void {
  const hook = globalThis.__cr_onVarsChanged;
  if (typeof hook === "function") hook();
  else invalidateVarCache();
}

export function writeVars(next: Record<string, string>, replace: boolean): void {
  globalThis.__cr_vars = replace ? {...next} : {...globalThis.__cr_vars, ...next};
  notifyVarsChanged();
}
