import {getNodeRect} from "../../native-api/geometry.js";
import {getScrollY, getViewportHeight, scrollTo} from "../../native-api/scroll.js";
import type {CrInstance} from "../instance-types.js";
import {modifierBits} from "../wire-event.js";
import type {CrNodeHandle} from "../types.js";
import {reactPropsOf} from "./element-record.js";
import {hostAncestorWithTag, isDisabledControl} from "./element-tree.js";
import keyOf from "./event-keys.js";
import {activeOption, setActive, syncListbox} from "./listbox-rows.js";
import {commitSelection, draftSelection, draggedTo, finishDraft, hasCommand, hasShift, isDrafting, onlyOption, pickedWith, rangeTo, selectAll} from "./listbox-selection.js";
import {pageOption, STEP_KEYS, stepOption, typeAheadOption} from "./option-navigation.js";
import {isMultiple, isOptionDisabled, optionsOf} from "./options.js";
import {displaySize, isListboxProps} from "./select-size.js";
import type {CrRoutedEvent} from "./types.js";

const PRIMARY_BUTTON = 1;

const PAGE_KEYS: Readonly<Record<string, number>> = {PageDown: 1, PageUp: -1};

export function isListbox(select: CrInstance): boolean {
  return isListboxProps(reactPropsOf(select));
}

function selectionModifiers(select: CrInstance, modifiers: number): number {
  return isMultiple(select) ? modifiers : 0;
}

function moveActive(select: CrInstance, option: CrInstance): void {
  setActive(select, option, true);
  syncListbox(select);
}

function revealOption(select: CrInstance, option: CrInstance): void {
  const handle = select.hostHandle as CrNodeHandle;
  const box = getNodeRect(handle);
  const row = getNodeRect(option.hostHandle as CrNodeHandle);
  if (!box || !row) return;

  const visible = getViewportHeight(handle) || box.h;
  const above = box.y - row.y;
  const below = row.y + row.h - (box.y + visible);
  if (above > 0) scrollTo(handle, {y: getScrollY(handle) - above});
  else if (below > 0) scrollTo(handle, {y: getScrollY(handle) + below});
}

function stepTo(select: CrInstance, option: CrInstance, modifiers: number): void {
  if (hasShift(modifiers)) commitSelection(select, rangeTo(select, option));
  else if (hasCommand(modifiers)) moveActive(select, option);
  else commitSelection(select, onlyOption(select, option));
  revealOption(select, option);
}

function pressSpace(select: CrInstance, modifiers: number): void {
  const option = activeOption(select) ?? stepOption(optionsOf(select), null, 1);
  if (option && !isOptionDisabled(option)) commitSelection(select, pickedWith(select, option, modifiers));
}

function typeAhead(select: CrInstance, key: string): boolean {
  const found = typeAheadOption(optionsOf(select), key);
  if (found) stepTo(select, found, 0);

  return found !== null;
}

function navigationTarget(select: CrInstance, key: string): CrInstance | null | undefined {
  const options = optionsOf(select);
  const delta = STEP_KEYS[key];
  if (delta !== undefined) return stepOption(options, activeOption(select), delta);

  const direction = PAGE_KEYS[key];
  if (direction === undefined) return undefined;

  const pageRows = displaySize(reactPropsOf(select)) - 1;

  return pageOption(options, activeOption(select), direction, pageRows);
}

function isSelectAll(select: CrInstance, key: string, modifiers: number): boolean {
  return key.toLowerCase() === "a" && hasCommand(modifiers) && isMultiple(select);
}

function listboxKey(select: CrInstance, key: string, modifiers: number): boolean {
  if (isSelectAll(select, key, modifiers)) {
    selectAll(select);

    return true;
  }

  const target = navigationTarget(select, key);
  if (target !== undefined) {
    if (target) stepTo(select, target, selectionModifiers(select, modifiers));

    return true;
  }

  if (key === " ") {
    pressSpace(select, selectionModifiers(select, modifiers));

    return true;
  }

  return !hasCommand(modifiers) && typeAhead(select, key);
}

function isPrimaryHeld(event: CrRoutedEvent): boolean {
  return (Number(event.buttons) & PRIMARY_BUTTON) !== 0;
}

function endsDrag(event: CrRoutedEvent): boolean {
  if (event.type === "pointerMove") return !isPrimaryHeld(event);

  return event.type === "pointerUp" || event.type === "pointerCancel";
}

export function listboxEvent(select: CrInstance, event: CrRoutedEvent): boolean {
  if (isDrafting(select) && endsDrag(event)) finishDraft(select);

  if (event.type !== "keyDown") return false;

  return listboxKey(select, keyOf(event), modifierBits(event));
}

function isPrimaryPress(event: CrRoutedEvent): boolean {
  return event.type === "pointerDown" && Number(event.button ?? 0) === 0;
}

function isPrimaryDrag(select: CrInstance, event: CrRoutedEvent): boolean {
  if (event.type !== "pointerMove" && event.type !== "pointerEnter") return false;

  return isDrafting(select) && isPrimaryHeld(event);
}

function pressOption(select: CrInstance, option: CrInstance, event: CrRoutedEvent): void {
  if (isDrafting(select)) finishDraft(select);

  draftSelection(select, pickedWith(select, option, selectionModifiers(select, modifierBits(event))));
}

export function listedOptionEvent(option: CrInstance, event: CrRoutedEvent): void {
  const select = hostAncestorWithTag(option, "select");
  if (!select || isDisabledControl(select) || isOptionDisabled(option)) return;

  if (isPrimaryPress(event)) pressOption(select, option, event);
  else if (isPrimaryDrag(select, event) && activeOption(select) !== option) {
    draftSelection(select, draggedTo(select, option));
  }
}
