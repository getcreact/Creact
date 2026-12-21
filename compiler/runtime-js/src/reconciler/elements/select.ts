import {installElementLayer} from "../../dom/element-layer.js";
import {deferToCommitEnd} from "../commit-batch.js";
import type {CrInstance} from "../instance-types.js";
import {elementState} from "./element-record.js";
import {focusable} from "./element-props.js";
import {hostAncestorWithTag, isDisabledControl} from "./element-tree.js";
import keyOf from "./event-keys.js";
import {isListbox, listboxEvent, listedOptionEvent} from "./listbox.js";
import {syncListbox, unlistOptions} from "./listbox-rows.js";
import {isOptionSelected, optionsOf, selectedOption, selectedOptions} from "./options.js";
import {releaseParts, removeParts} from "./parts.js";
import {registerElementBehavior} from "./registry.js";
import {keyWhileClosed, keyWhileOpen} from "./select-keys.js";
import {syncSelectLabel} from "./select-label.js";
import {closePopup, installSelectPopup, openPopup, popupOf} from "./select-popup.js";
import {ensureListboxRowsRule, isListboxProps} from "./select-size.js";
import type {CrElementBehavior, CrElementState, CrProps, CrRoutedEvent} from "./types.js";

function showAsListbox(select: CrInstance): void {
  const state = elementState(select);
  if (state.listbox !== true) {
    state.listbox = true;
    removeParts(select);
  }

  syncListbox(select);
}

function showAsDropdown(select: CrInstance): void {
  const state = elementState(select);
  if (state.listbox === true) {
    delete state.listbox;
    unlistOptions(select);
  }

  syncSelectLabel(select);
}

function syncSelect(select: CrInstance): void {
  if (select.hostHandle === 0) return;

  if (isListbox(select)) showAsListbox(select);
  else showAsDropdown(select);
}

function queueSync(select: CrInstance): void {
  deferToCommitEnd(syncSelect, select);
}

function syncOwningSelect(option: CrInstance): void {
  const select = hostAncestorWithTag(option, "select");
  if (select) queueSync(select);
}

function hiddenProps(props: CrProps): CrProps {
  return {...props, display: "none"};
}

function listboxProps(props: CrProps): CrProps {
  ensureListboxRowsRule(props);
  const out = {...focusable(props), role: "listbox"};

  return props.multiple ? {...out, "aria-multiselectable": true} : out;
}

function selectProps(props: CrProps, state: CrElementState): CrProps {
  if (isListboxProps(props)) return listboxProps(props);

  const out = focusable(props);

  return state.open ? {...out, open: true, "aria-expanded": true} : out;
}

function optionProps(props: CrProps, state: CrElementState): CrProps {
  if (state.listed !== true) return hiddenProps(props);

  return {
    ...props,
    role: "option",
    "aria-selected": state.picked === true,
    "data-active": state.active === true ? "true" : undefined,
  };
}

function groupProps(props: CrProps, state: CrElementState): CrProps {
  return state.listed === true ? {...props, role: "group"} : hiddenProps(props);
}

function togglePopup(select: CrInstance): void {
  if (popupOf(select)) closePopup();
  else openPopup(select);
}

function dropdownEvent(select: CrInstance, event: CrRoutedEvent): boolean {
  if (event.type === "pointerDown" && Number(event.button ?? 0) === 0) {
    togglePopup(select);

    return false;
  }

  if (event.type !== "keyDown") return false;

  const key = keyOf(event);
  const open = popupOf(select);

  return open ? keyWhileOpen(open, key, event) : keyWhileClosed(select, key, event);
}

const selectBehavior: CrElementBehavior = {
  props: selectProps,
  mounted: queueSync,
  updated: queueSync,
  released(node) {
    if (popupOf(node)) closePopup(false);

    releaseParts(node);
  },
  event(node, event, prevented) {
    if (prevented || isDisabledControl(node)) return false;

    return isListbox(node) ? listboxEvent(node, event) : dropdownEvent(node, event);
  },
};

const optionBehavior: CrElementBehavior = {
  props: optionProps,
  mounted: syncOwningSelect,
  updated: syncOwningSelect,
  event(option, event, prevented) {
    if (!prevented && elementState(option).listed === true) listedOptionEvent(option, event);
  },
};

function selectedIndex(select: CrInstance): number {
  const chosen = selectedOption(select);

  return chosen ? optionsOf(select).indexOf(chosen) : -1;
}

export default function installSelect(): void {
  registerElementBehavior("select", selectBehavior);
  registerElementBehavior("option", optionBehavior);
  registerElementBehavior("optgroup", {props: groupProps});
  installSelectPopup();
  installElementLayer({
    options: optionsOf,
    selectedOptions,
    selected: isOptionSelected,
    selectedIndex,
  });
}
