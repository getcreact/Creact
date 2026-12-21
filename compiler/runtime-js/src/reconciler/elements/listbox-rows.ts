import type {CrInstance} from "../instance-types.js";
import {refreshElement} from "../instances.js";
import {elementState, elementTag, reactPropsOf} from "./element-record.js";
import {optionsOf, selectedOption, selectedOptions} from "./options.js";
import {removeParts, syncPart} from "./parts.js";
import {ListboxPart} from "./types.js";

function markRow(node: CrInstance, picked: boolean, active: boolean): void {
  const state = elementState(node);
  if (state.listed === true && state.picked === picked && state.active === active) return;

  state.listed = true;
  state.picked = picked;
  state.active = active;
  refreshElement(node);
}

function unmarkRow(node: CrInstance): void {
  const state = elementState(node);
  if (state.listed !== true) return;

  delete state.listed;
  delete state.picked;
  delete state.active;
  refreshElement(node);
}

function groupsOf(select: CrInstance): CrInstance[] {
  return select.children.filter((child) => elementTag(child) === "optgroup");
}

function syncGroup(group: CrInstance): void {
  markRow(group, false, false);
  const label = reactPropsOf(group).label;
  syncPart(group, ListboxPart.OptgroupLabel, {children: String(label ?? "")}, "text", true);
}

function unlistGroup(group: CrInstance): void {
  unmarkRow(group);
  removeParts(group);
}

export function activeOption(select: CrInstance): CrInstance | null {
  const active = elementState(select).activeOption as CrInstance | undefined;
  if (active && optionsOf(select).includes(active)) return active;

  return selectedOption(select);
}

export function setActive(select: CrInstance, option: CrInstance, anchor: boolean): void {
  const state = elementState(select);
  state.activeOption = option;
  if (anchor) state.anchorOption = option;
}

export function syncListbox(select: CrInstance): void {
  if (select.hostHandle === 0) return;

  const chosen = new Set(selectedOptions(select));
  const active = activeOption(select);
  for (const option of optionsOf(select)) markRow(option, chosen.has(option), option === active);
  for (const group of groupsOf(select)) syncGroup(group);
}

export function unlistOptions(select: CrInstance): void {
  for (const option of optionsOf(select)) unmarkRow(option);
  for (const group of groupsOf(select)) unlistGroup(group);
}
