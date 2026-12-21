import {asObject} from "./lcss.js";

const MAX_FLOAT32_DIGITS = 9;

export function roundFloat(value: number): number {
  if (!Number.isFinite(value)) return value;

  const single = Math.fround(value);
  for (let digits = 1; digits < MAX_FLOAT32_DIGITS; digits++) {
    for (const source of [value, single]) {
      const shortest = Number(source.toPrecision(digits));
      if (Math.fround(shortest) === single) return shortest;
    }
  }

  return single;
}

export function effectNum(value: number): string {
  if (!Number.isFinite(value)) return "0";

  return String(Math.round(value * 1000) / 1000);
}

export function percentText(fraction: number): string {
  return `${effectNum(fraction * 100)}%`;
}

export function numberText(value: number): string {
  return String(roundFloat(value));
}

export function timeText(value: unknown): string | null {
  const time = asObject(value);
  if (time == null || typeof time.value !== "number") return null;

  const unit = time.type === "milliseconds" ? "ms" : "s";

  return `${numberText(time.value)}${unit}`;
}
