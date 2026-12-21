import {invalidateStyleCache} from "../style/invalidation.js";
import {LISTBOX_ROWS, listboxRowsRule} from "../style/ua-select.js";
import {registerUaRules} from "../style/ua-styles.js";
import type {CrProps} from "./types.js";

const sizesWithRules = new Set<string>();

export function displaySize(props: CrProps): number {
  const size = Number.parseInt(String(props.size ?? ""), 10);
  if (size > 0) return size;

  return props.multiple ? LISTBOX_ROWS : 1;
}

export function isListboxProps(props: CrProps): boolean {
  return !!props.multiple || displaySize(props) > 1;
}

export function ensureListboxRowsRule(props: CrProps): void {
  if (props.size == null || !isListboxProps(props)) return;

  const size = String(props.size);
  if (sizesWithRules.has(size)) return;

  sizesWithRules.add(size);
  const rule = listboxRowsRule(size, displaySize(props));
  registerUaRules(() => [rule]);
  invalidateStyleCache();
}
