import type {CrInstance} from "../instance-types.js";
import {isOptionDisabled, optionLabel} from "./options.js";

const TYPEAHEAD_RESET_MS = 1000;

export const STEP_KEYS: Readonly<Record<string, number>> = {
  ArrowDown: 1,
  ArrowUp: -1,
  Home: Number.NEGATIVE_INFINITY,
  End: Number.POSITIVE_INFINITY,
};

let typed = "";

let typedAt = 0;

export function enabledOptions(options: readonly CrInstance[]): CrInstance[] {
  return options.filter((option) => !isOptionDisabled(option));
}

function steppedIndex(enabled: readonly CrInstance[], from: CrInstance | null, delta: number): number {
  if (delta === Number.NEGATIVE_INFINITY) return 0;

  if (delta === Number.POSITIVE_INFINITY) return enabled.length - 1;

  const position = from ? enabled.indexOf(from) : -1;
  const start = position >= 0 ? position : delta > 0 ? -1 : enabled.length;

  return Math.min(enabled.length - 1, Math.max(0, start + delta));
}

export function stepOption(options: readonly CrInstance[], from: CrInstance | null, delta: number): CrInstance | null {
  const enabled = enabledOptions(options);

  return enabled[steppedIndex(enabled, from, delta)] ?? null;
}

export function pageOption(options: readonly CrInstance[], from: CrInstance | null, direction: number, rows: number): CrInstance | null {
  const start = from ? options.indexOf(from) : direction > 0 ? -1 : options.length;
  let found: CrInstance | null = null;
  for (let i = start + direction; i >= 0 && i < options.length; i += direction) {
    const option = options[i];
    if (!option || isOptionDisabled(option)) continue;

    found = option;
    if (Math.abs(i - start) >= rows) break;
  }

  return found;
}

export function typeAheadOption(options: readonly CrInstance[], key: string): CrInstance | null {
  if (key.length !== 1 || key === " ") return null;

  const now = Date.now();
  typed = now - typedAt > TYPEAHEAD_RESET_MS ? key : typed + key;
  typedAt = now;
  const wanted = typed.toLowerCase();

  return options.find((option) => !isOptionDisabled(option) && optionLabel(option).toLowerCase().startsWith(wanted)) ?? null;
}
