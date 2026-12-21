import type {CrInstance} from "../instance-types.js";
import {STEP_KEYS, stepOption, typeAheadOption} from "./option-navigation.js";
import {optionsOf, selectedOption} from "./options.js";
import {chooseOption} from "./select-label.js";
import {closePopup, highlight, openPopup, pickActive} from "./select-popup.js";
import type {CrRoutedEvent, CrSelectPopup} from "./types.js";

const OPEN_KEYS: ReadonlySet<string> = new Set(["Enter", " ", "F4"]);

function hasAlt(event: CrRoutedEvent): boolean {
  return !!event.altKey || !!event.alt;
}

function opensPopup(key: string, event: CrRoutedEvent): boolean {
  return OPEN_KEYS.has(key) || ((key === "ArrowDown" || key === "ArrowUp") && hasAlt(event));
}

export function keyWhileOpen(current: CrSelectPopup, key: string, event: CrRoutedEvent): boolean {
  switch (key) {
    case "Escape":
      closePopup();

      return true;
    case "Tab":
      closePopup(false);

      return false;
    case "Enter":
    case " ":
      pickActive(current);

      return true;
  }

  const delta = STEP_KEYS[key];
  if (delta !== undefined && hasAlt(event)) {
    pickActive(current);

    return true;
  }

  const next = delta === undefined ? typeAheadOption(current.options, key) : stepOption(current.options, current.options[current.active] ?? null, delta);
  if (next) highlight(current, current.options.indexOf(next));

  return next !== null || delta !== undefined;
}

export function keyWhileClosed(select: CrInstance, key: string, event: CrRoutedEvent): boolean {
  if (opensPopup(key, event)) {
    openPopup(select);

    return true;
  }

  const delta = STEP_KEYS[key];
  const options = optionsOf(select);
  const next = delta === undefined ? typeAheadOption(options, key) : stepOption(options, selectedOption(select), delta);
  if (!next) return false;

  chooseOption(select, next);

  return true;
}
