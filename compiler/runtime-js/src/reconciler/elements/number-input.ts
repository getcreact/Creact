import {opSetProps} from "../host-ops.js";
import type {CrInstance} from "../instance-types.js";
import {reactPropsOf} from "./element-record.js";
import {allowedNumberStep} from "../validity-values.js";
import {decimalsOf, numberOr} from "./element-props.js";
import {acceptsUserInput} from "./element-tree.js";
import keyOf from "./event-keys.js";
import type {CrProps, CrRoutedEvent} from "./types.js";
import {commitValue, controlValue} from "./view.js";

function stepsFromBase(offset: number, step: number, direction: number): number {
  const raw = offset / step;
  const nearest = Math.round(raw);
  const exact = Math.abs(raw - nearest) < 1e-9 ? nearest : raw;

  return direction > 0 ? Math.floor(exact) + 1 : Math.ceil(exact) - 1;
}

function steppedValue(props: CrProps, current: string, direction: number): string {
  const step = allowedNumberStep(props.step) ?? 1;
  const min = numberOr(props.min, Number.NEGATIVE_INFINITY);
  const max = numberOr(props.max, Number.POSITIVE_INFINITY);
  const base = Number.isFinite(min) ? min : 0;
  const steps = stepsFromBase(numberOr(current, base) - base, step, direction);
  const decimals = Math.max(decimalsOf(step), decimalsOf(base));

  return String(Math.min(max, Math.max(min, Number((base + steps * step).toFixed(decimals)))));
}

function stepNumber(node: CrInstance, direction: number): void {
  const props = reactPropsOf(node);
  const current = controlValue(node);
  const text = steppedValue(props, current, direction);
  if (text === current) return;

  const controlled = props.value !== undefined;
  if (!controlled) opSetProps(node.hostHandle, {value: text});

  commitValue(node, text);
  if (controlled) {
    const shown = node.hostProps.value == null ? "" : String(node.hostProps.value);
    opSetProps(node.hostHandle, {value: shown});
  }
}

export function numberEvent(node: CrInstance, event: CrRoutedEvent, prevented: boolean): boolean {
  if (event.type !== "keyDown" || prevented || !acceptsUserInput(node)) return false;

  const key = keyOf(event);
  if (key !== "ArrowUp" && key !== "ArrowDown") return false;

  stepNumber(node, key === "ArrowUp" ? 1 : -1);

  return true;
}
