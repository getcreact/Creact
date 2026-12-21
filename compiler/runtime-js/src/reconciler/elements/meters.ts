import type {CrInstance} from "../instance-types.js";
import {reactPropsOf} from "./element-record.js";
import {numberOr, percent} from "./element-props.js";
import {releaseParts, syncPart} from "./parts.js";
import {registerElementBehavior} from "./registry.js";
import {type CrElementBehavior, type CrProps, MeterPart, MeterRegion} from "./types.js";

function syncProgress(node: CrInstance): void {
  if (node.hostHandle === 0) return;

  const props = reactPropsOf(node);
  const max = Math.max(numberOr(props.max, 1), Number.EPSILON);
  const indeterminate = props.value == null;
  const fraction = indeterminate ? 0.3 : numberOr(props.value, 0) / max;
  syncPart(node, MeterPart.ProgressValue, {indeterminate, style: {width: percent(fraction)}});
}

function zoneOf(value: number, low: number, high: number): number {
  if (value < low) return 0;

  return value > high ? 2 : 1;
}

function meterRegion(props: CrProps): MeterRegion {
  const min = numberOr(props.min, 0);
  const max = Math.max(min, numberOr(props.max, 1));
  const value = Math.min(max, Math.max(min, numberOr(props.value, 0)));
  const low = Math.min(max, Math.max(min, numberOr(props.low, min)));
  const high = Math.min(max, Math.max(low, numberOr(props.high, max)));
  const optimum = Math.min(max, Math.max(min, numberOr(props.optimum, (min + max) / 2)));
  const distance = Math.abs(zoneOf(value, low, high) - zoneOf(optimum, low, high));
  if (distance === 0) return MeterRegion.Optimum;

  return distance === 1 || (optimum >= low && optimum <= high) ? MeterRegion.Suboptimum : MeterRegion.Bad;
}

function syncMeter(node: CrInstance): void {
  if (node.hostHandle === 0) return;

  const props = reactPropsOf(node);
  const min = numberOr(props.min, 0);
  const max = Math.max(min, numberOr(props.max, 1));
  const value = numberOr(props.value, 0);
  const fraction = max > min ? (value - min) / (max - min) : 0;
  syncPart(node, MeterPart.MeterValue, {
    "data-region": meterRegion(props),
    style: {width: percent(fraction)},
  });
}

const progressBehavior: CrElementBehavior = {
  mounted: syncProgress,
  updated: syncProgress,
  released: releaseParts,
};

const meterBehavior: CrElementBehavior = {
  mounted: syncMeter,
  updated: syncMeter,
  released: releaseParts,
};

export default function installMeters(): void {
  registerElementBehavior("progress", progressBehavior);
  registerElementBehavior("meter", meterBehavior);
}
