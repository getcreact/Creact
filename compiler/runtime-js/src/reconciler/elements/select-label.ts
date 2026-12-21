import type {CrInstance} from "../instance-types.js";
import {optionLabel, optionValue, selectedOption} from "./options.js";
import {syncPart} from "./parts.js";
import {SelectLabelPart} from "./types.js";
import {commitValue} from "./view.js";

export function syncSelectLabel(select: CrInstance): void {
  if (select.hostHandle === 0) return;

  const chosen = selectedOption(select);
  syncPart(select, SelectLabelPart.Label, {children: chosen ? optionLabel(chosen) : ""}, "text");
  syncPart(select, SelectLabelPart.Arrow, {disabled: select.rawProps.disabled});
}

export function chooseOption(select: CrInstance, option: CrInstance): void {
  if (selectedOption(select) !== option) commitValue(select, optionValue(option), syncSelectLabel);
}
