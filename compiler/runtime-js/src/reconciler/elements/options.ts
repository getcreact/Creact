import type {CrInstance} from "../instance-types.js";
import {elementState, elementTag, reactPropsOf} from "./element-record.js";
import {hostAncestorWithTag, hostParentOf} from "./element-tree.js";
import {displaySize} from "./select-size.js";

function textOfChildren(children: unknown): string {
  if (children == null || typeof children === "boolean") return "";

  if (Array.isArray(children)) return children.map(textOfChildren).join("");

  if (typeof children === "string" || typeof children === "number") return String(children);

  return "";
}

export function optionLabel(option: CrInstance): string {
  const props = reactPropsOf(option);
  if (typeof props.label === "string") return props.label;

  return textOfChildren(props.children).replace(/\s+/g, " ").trim();
}

export function optionValue(option: CrInstance): string {
  const props = reactPropsOf(option);
  if (props.value != null) return String(props.value);

  return optionLabel(option);
}

export function isOptionDisabled(option: CrInstance): boolean {
  if (reactPropsOf(option).disabled) return true;

  const parent = hostParentOf(option);

  return parent !== null && elementTag(parent) === "optgroup" && !!reactPropsOf(parent).disabled;
}

function collectOptions(node: CrInstance, options: CrInstance[]): void {
  for (const child of node.children) {
    if (child.kind !== "element") continue;

    const tag = elementTag(child);
    if (tag === "option") options.push(child);
    else if (tag === "optgroup") collectOptions(child, options);
  }
}

export function optionsOf(select: CrInstance): CrInstance[] {
  const options: CrInstance[] = [];
  collectOptions(select, options);

  return options;
}

function chosenRaw(select: CrInstance): unknown {
  const props = reactPropsOf(select);
  const state = elementState(select);

  return state.pendingValue ?? state.draftValue ?? props.value ?? state.value ?? props.defaultValue;
}

export function isMultiple(select: CrInstance): boolean {
  return !!reactPropsOf(select).multiple;
}

function isMarkedSelected(option: CrInstance): boolean {
  return !!reactPropsOf(option).selected;
}

function optionsWithValues(options: readonly CrInstance[], raw: unknown): CrInstance[] {
  const wanted = new Set((Array.isArray(raw) ? raw : [raw]).map(String));

  return options.filter((option) => wanted.has(optionValue(option)));
}

function fallbackChoice(select: CrInstance, options: readonly CrInstance[], fromMarks: boolean): CrInstance | undefined {
  if (fromMarks && displaySize(reactPropsOf(select)) > 1) return undefined;

  return options.find((option) => !isOptionDisabled(option));
}

function singleChoice(select: CrInstance, options: readonly CrInstance[], chosen: readonly CrInstance[], fromMarks: boolean): CrInstance | undefined {
  const pick = fromMarks ? chosen[chosen.length - 1] : chosen[0];

  return pick ?? fallbackChoice(select, options, fromMarks);
}

export function selectedOptions(select: CrInstance): CrInstance[] {
  const options = optionsOf(select);
  const raw = chosenRaw(select);
  const fromMarks = raw == null;
  const chosen = fromMarks ? options.filter(isMarkedSelected) : optionsWithValues(options, raw);
  if (isMultiple(select)) return chosen;

  const single = singleChoice(select, options, chosen, fromMarks);

  return single ? [single] : [];
}

export function selectValues(select: CrInstance): string[] {
  return selectedOptions(select).map(optionValue);
}

export function selectedOption(select: CrInstance): CrInstance | null {
  return selectedOptions(select)[0] ?? null;
}

export function isOptionSelected(option: CrInstance): boolean {
  const select = hostAncestorWithTag(option, "select");

  return select !== null && selectedOptions(select).includes(option);
}
