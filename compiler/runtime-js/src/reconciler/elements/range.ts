import {getNodeRect} from "../../native-api/geometry.js";
import type {CrInstance} from "../instance-types.js";
import type {CrNodeHandle} from "../types.js";
import {elementState, reactPropsOf} from "./element-record.js";
import {allowedNumberStep} from "../validity-values.js";
import {decimalsOf, numberOr, percent} from "./element-props.js";
import {acceptsUserInput} from "./element-tree.js";
import keyOf from "./event-keys.js";
import {syncPart} from "./parts.js";
import {type CrProps, type CrRoutedEvent, RangePart} from "./types.js";
import {commitValue, controlValue} from "./view.js";

interface CrRangeSpec {
  readonly min: number;
  readonly max: number;
  readonly step: number | null;
}

function rangeSpec(props: CrProps): CrRangeSpec {
  const min = numberOr(props.min, 0);
  const max = Math.max(min, numberOr(props.max, 100));

  return {min, max, step: allowedNumberStep(props.step)};
}

function snap(value: number, spec: CrRangeSpec): number {
  const clamped = Math.min(spec.max, Math.max(spec.min, value));
  if (spec.step === null) return clamped;

  const steps = Math.round((clamped - spec.min) / spec.step);
  const snapped = spec.min + steps * spec.step;

  return Math.min(spec.max, Number(snapped.toFixed(Math.min(decimalsOf(spec.step) + 2, 12))));
}

function rangeValue(node: CrInstance): number {
  const spec = rangeSpec(reactPropsOf(node));

  return snap(numberOr(controlValue(node), spec.min + (spec.max - spec.min) / 2), spec);
}

function rangeFraction(node: CrInstance): number {
  const spec = rangeSpec(reactPropsOf(node));
  const span = spec.max - spec.min;

  return span > 0 ? (rangeValue(node) - spec.min) / span : 0;
}

export function syncRangeParts(node: CrInstance): void {
  if (node.hostHandle === 0) return;

  const position = percent(rangeFraction(node));
  const disabled = node.rawProps.disabled;
  syncPart(node, RangePart.Track, {disabled});
  syncPart(node, RangePart.Fill, {disabled, style: {width: position}});
  syncPart(node, RangePart.Thumb, {disabled, style: {left: position}});
}

function setRangeValue(node: CrInstance, value: number): void {
  const next = snap(value, rangeSpec(reactPropsOf(node)));
  if (next !== rangeValue(node)) commitValue(node, String(next), syncRangeParts);
}

function rangeFromPointer(node: CrInstance, event: CrRoutedEvent): void {
  const width = numberOr(event.tw, getNodeRect(node.hostHandle as CrNodeHandle)?.w ?? 0);
  const x = numberOr(event.localX ?? event.offsetX, Number.NaN);
  if (!(width > 0) || !Number.isFinite(x)) return;

  const spec = rangeSpec(reactPropsOf(node));
  const fraction = Math.min(1, Math.max(0, x / width));
  setRangeValue(node, spec.min + fraction * (spec.max - spec.min));
}

function keyTarget(spec: CrRangeSpec, value: number, key: string): number | undefined {
  const step = spec.step ?? (spec.max - spec.min) / 100;
  const page = Math.max(step, (spec.max - spec.min) / 10);
  switch (key) {
    case "ArrowRight":
    case "ArrowUp":
      return value + step;
    case "ArrowLeft":
    case "ArrowDown":
      return value - step;
    case "PageUp":
      return value + page;
    case "PageDown":
      return value - page;
    case "Home":
      return spec.min;
    case "End":
      return spec.max;
    default:
      return undefined;
  }
}

function rangeKey(node: CrInstance, key: string): boolean {
  const next = keyTarget(rangeSpec(reactPropsOf(node)), rangeValue(node), key);
  if (next === undefined) return false;

  setRangeValue(node, next);

  return true;
}

function capturePointer(node: CrInstance, event: CrRoutedEvent, capture: boolean): void {
  const native = globalThis.__cr_native;
  const id = numberOr(event.pointerId, 1);
  if (capture) native?.setPointerCapture?.(node.hostHandle, id);
  else native?.releasePointerCapture?.(node.hostHandle, id);
}

export function rangeEvent(node: CrInstance, event: CrRoutedEvent, prevented: boolean): boolean {
  const state = elementState(node);
  switch (event.type) {
    case "pointerDown":
      if (prevented || !acceptsUserInput(node) || numberOr(event.button, 0) !== 0) return false;

      state.dragging = true;
      capturePointer(node, event, true);
      rangeFromPointer(node, event);

      return true;
    case "pointerMove":
      if (!state.dragging) return false;

      rangeFromPointer(node, event);

      return true;
    case "pointerUp":
    case "pointerCancel":
      if (!state.dragging) return false;

      state.dragging = false;
      capturePointer(node, event, false);

      return true;
    case "keyDown":
      return !prevented && acceptsUserInput(node) && rangeKey(node, keyOf(event));
    default:
      return false;
  }
}
