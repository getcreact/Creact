/** @jsxImportSource ../../src */
import type {CrElement} from "../../src/dom/element.js";
import type {CrInstance} from "../../src/reconciler/instance-types.js";
import {hostProps, nodesByTag, pointer} from "./elements.js";

export type CrPicked = {target: CrElement};

export const SHIFT = {shiftKey: true};

export const CTRL = {ctrlKey: true};

export function valuesOf(target: CrElement): string[] {
  return target.selectedOptions.map((o) => o.value);
}

export function Fruits({onPick, initial = ["b"]}: {onPick?: (values: string[]) => void; initial?: string[]}) {
  return (
    <select id="sel" name="fruit" multiple defaultValue={initial} onChange={(e: CrPicked) => onPick?.(valuesOf(e.target))}>
      <option value="a">Apple</option>
      <option value="b">Banana</option>
      <option value="c" disabled>
        Cherry
      </option>
      <option value="d">Date</option>
      <option value="e">Elder</option>
    </select>
  );
}

export async function option(index: number): Promise<CrInstance> {
  const row = nodesByTag("option")[index];
  if (!row) throw new Error(`no option at index ${index}`);

  return row;
}

export async function press(index: number, extra: Record<string, unknown> = {}): Promise<void> {
  pointer(await option(index), "pointerDown", extra);
  pointer(await option(index), "pointerUp", extra);
}

export async function drag(fromIndex: number, overIndexes: readonly number[]): Promise<void> {
  pointer(await option(fromIndex), "pointerDown");
  for (const index of overIndexes) pointer(await option(index), "pointerMove", {buttons: 1});
}

export async function release(index: number): Promise<void> {
  pointer(await option(index), "pointerUp");
}

export async function marks(): Promise<boolean[]> {
  return nodesByTag("option").map((o) => hostProps(o.hostHandle)["aria-selected"] === true);
}
