import setFocus from "../../native-api/focus.js";
import {getNodeRect} from "../../native-api/geometry.js";
import {flushCommands, opAppendChild, opDestroy, opRemoveChild} from "../host-ops.js";
import type {CrInstance} from "../instance-types.js";
import {materialize, refreshElement, releaseSubtree, updateElementInstance} from "../instances.js";
import {promoteToTopLayer, topLayerContainer} from "../top-layer.js";
import type {CrNodeHandle} from "../types.js";
import {elementState, reactPropsOf} from "./element-record.js";
import {isDisabledControl} from "./element-tree.js";
import {isOptionDisabled, optionLabel, optionsOf, selectedOption} from "./options.js";
import {createTagged} from "./parts.js";
import {registerElementBehavior} from "./registry.js";
import {chooseOption} from "./select-label.js";
import {type CrElementBehavior, type CrProps, type CrSelectPopup, SelectPopupPart} from "./types.js";

const POPUP_GAP = 2;

const ROW_HEIGHT = 24;

let popup: CrSelectPopup | null = null;

export function popupOf(select: CrInstance): CrSelectPopup | null {
  return popup?.select === select ? popup : null;
}

function rowProps(option: CrInstance, active: boolean, selected: boolean): CrProps {
  return {
    children: optionLabel(option) || " ",
    selected,
    disabled: isOptionDisabled(option),
    "data-active": active ? "true" : undefined,
  };
}

function listPosition(select: CrInstance, rows: number): CrProps {
  const rect = getNodeRect(select.hostHandle as CrNodeHandle) ?? {x: 0, y: 0, w: 160, h: 0};
  const viewportWidth = globalThis.__cr_viewport?.width ?? 0;
  const viewportHeight = globalThis.__cr_viewport?.height ?? 0;
  const wanted = Math.min(rows * ROW_HEIGHT + 8, viewportHeight > 0 ? viewportHeight * 0.6 : 320);
  const below = viewportHeight - (rect.y + rect.h);
  const placeAbove = viewportHeight > 0 && below < wanted && rect.y > below;
  const style: CrProps = {
    position: "absolute",
    left: Math.max(0, Math.min(rect.x, Math.max(0, viewportWidth - rect.w))),
    minWidth: rect.w,
    maxHeight: Math.max(ROW_HEIGHT * 3, placeAbove ? rect.y - POPUP_GAP : below - POPUP_GAP),
  };
  if (placeAbove) style.bottom = viewportHeight - rect.y + POPUP_GAP;
  else style.top = rect.y + rect.h + POPUP_GAP;

  return style;
}

function buildPopup(select: CrInstance): CrSelectPopup {
  const options = optionsOf(select);
  const chosen = selectedOption(select);
  const active = Math.max(0, chosen ? options.indexOf(chosen) : 0);
  const backdrop = createTagged(SelectPopupPart.Backdrop, "box", {});
  const list = createTagged(SelectPopupPart.Popup, "box", {style: listPosition(select, options.length)});
  const rows = options.map((option, i) => createTagged(SelectPopupPart.Option, "text", rowProps(option, i === active, option === chosen)));
  list.parent = backdrop;
  for (const row of rows) row.parent = list;

  list.children = rows;
  backdrop.children = [list];

  return {select, backdrop, rows, options, active};
}

export function openPopup(select: CrInstance): void {
  if (popup?.select === select || isDisabledControl(select)) return;

  closePopup(false);
  const opened = buildPopup(select);
  popup = opened;
  const container = topLayerContainer(select);
  opened.backdrop.parent = container;
  promoteToTopLayer(opened.backdrop);
  opAppendChild(container.hostHandle, materialize(opened.backdrop));
  elementState(select).open = true;
  refreshElement(select);
  flushCommands();
}

export function closePopup(refocus = true): void {
  const current = popup;
  if (!current) return;

  popup = null;
  const container = current.backdrop.parent;
  if (container) opRemoveChild(container.hostHandle, current.backdrop.hostHandle);
  opDestroy(current.backdrop.hostHandle);
  releaseSubtree(current.backdrop);
  delete elementState(current.select).open;
  refreshElement(current.select);
  if (refocus) setFocus(current.select.hostHandle as CrNodeHandle);

  flushCommands();
}

function renderRow(current: CrSelectPopup, index: number, chosen: CrInstance | null): void {
  const row = current.rows[index];
  const option = current.options[index];
  if (!row || !option) return;

  updateElementInstance(row, {
    ...reactPropsOf(row),
    ...rowProps(option, index === current.active, option === chosen),
  });
}

export function highlight(current: CrSelectPopup, index: number): void {
  if (index < 0 || index >= current.rows.length) return;

  const chosen = selectedOption(current.select);
  const previous = current.active;
  current.active = index;
  renderRow(current, previous, chosen);
  if (index !== previous) renderRow(current, index, chosen);

  flushCommands();
}

export function pickActive(current: CrSelectPopup): void {
  const option = current.options[current.active];
  closePopup();
  if (option && !isOptionDisabled(option)) chooseOption(current.select, option);
}

const optionRowBehavior: CrElementBehavior = {
  event(row, event) {
    const current = popup;
    if (!current) return false;

    const index = current.rows.indexOf(row);
    const option = current.options[index];
    if (!option) return false;

    const disabled = isOptionDisabled(option);
    switch (event.type) {
      case "pointerEnter":
      case "pointerMove":
        if (current.active !== index && !disabled) highlight(current, index);

        return false;
      case "pointerDown":
        return true;
      case "click":
        if (!disabled) {
          current.active = index;
          pickActive(current);
        }

        return true;
      default:
        return false;
    }
  },
};

const popupListBehavior: CrElementBehavior = {
  event: (_list, event) => event.type === "pointerDown",
};

const popupBackdropBehavior: CrElementBehavior = {
  event(backdrop, event, prevented) {
    if (popup?.backdrop !== backdrop || event.type !== "pointerDown" || prevented) return false;

    closePopup();

    return true;
  },
};

export function installSelectPopup(): void {
  registerElementBehavior(SelectPopupPart.Option, optionRowBehavior);
  registerElementBehavior(SelectPopupPart.Popup, popupListBehavior);
  registerElementBehavior(SelectPopupPart.Backdrop, popupBackdropBehavior);
}
