import {Modifier} from "../event-types.js";
import type {CrInstance} from "../instance-types.js";
import {elementState} from "./element-record.js";
import {activeOption, setActive, syncListbox} from "./listbox-rows.js";
import {enabledOptions} from "./option-navigation.js";
import {isMultiple, optionsOf, optionValue, selectedOptions, selectValues} from "./options.js";
import {commitValue} from "./view.js";

export function hasShift(modifiers: number): boolean {
  return (modifiers & Modifier.Shift) !== 0;
}

export function hasCommand(modifiers: number): boolean {
  return (modifiers & (Modifier.Control | Modifier.Meta)) !== 0;
}

function sameValues(a: readonly string[], b: readonly string[]): boolean {
  return a.length === b.length && a.every((value, i) => value === b[i]);
}

function valuesIn(select: CrInstance, chosen: ReadonlySet<CrInstance>): string[] {
  return optionsOf(select)
    .filter((option) => chosen.has(option))
    .map(optionValue);
}

function commitValues(select: CrInstance, values: string[]): void {
  if (sameValues(values, selectValues(select))) syncListbox(select);
  else commitValue(select, isMultiple(select) ? values : (values[0] ?? ""), syncListbox);
}

export function commitSelection(select: CrInstance, chosen: ReadonlySet<CrInstance>): void {
  commitValues(select, valuesIn(select, chosen));
}

export function isDrafting(select: CrInstance): boolean {
  return elementState(select).draftValue !== undefined;
}

export function draftSelection(select: CrInstance, chosen: ReadonlySet<CrInstance>): void {
  elementState(select).draftValue = valuesIn(select, chosen);
  syncListbox(select);
}

export function finishDraft(select: CrInstance): void {
  const state = elementState(select);
  const draft = state.draftValue as string[];
  delete state.draftValue;
  commitValues(select, draft);
}

export function onlyOption(select: CrInstance, option: CrInstance): Set<CrInstance> {
  setActive(select, option, true);

  return new Set([option]);
}

function toggledOption(select: CrInstance, option: CrInstance): Set<CrInstance> {
  const chosen = new Set(selectedOptions(select));
  if (!chosen.delete(option)) chosen.add(option);

  setActive(select, option, true);

  return chosen;
}

function anchorFor(select: CrInstance, option: CrInstance): CrInstance {
  const state = elementState(select);
  const anchor = state.anchorOption as CrInstance | undefined;
  if (anchor && optionsOf(select).includes(anchor)) return anchor;

  const fallback = activeOption(select) ?? option;
  state.anchorOption = fallback;

  return fallback;
}

export function rangeTo(select: CrInstance, option: CrInstance): Set<CrInstance> {
  const options = optionsOf(select);
  const from = options.indexOf(anchorFor(select, option));
  const to = options.indexOf(option);
  setActive(select, option, false);

  return new Set(enabledOptions(options.slice(Math.min(from, to), Math.max(from, to) + 1)));
}

export function pickedWith(select: CrInstance, option: CrInstance, modifiers: number): Set<CrInstance> {
  if (hasShift(modifiers)) return rangeTo(select, option);

  if (hasCommand(modifiers)) return toggledOption(select, option);

  return onlyOption(select, option);
}

export function draggedTo(select: CrInstance, option: CrInstance): Set<CrInstance> {
  return isMultiple(select) ? rangeTo(select, option) : onlyOption(select, option);
}

export function selectAll(select: CrInstance): void {
  commitSelection(select, new Set(enabledOptions(optionsOf(select))));
}
