import {asObject} from "../values/lcss.js";

const MEDIA_EM_PX = 16;

const DPPX_PER_UNIT: ReadonlyMap<string, number> = new Map([
  ["dppx", 1],
  ["x", 1],
  ["dpi", 1 / 96],
  ["dpcm", 2.54 / 96],
]);

export function lengthPx(value: unknown): number | null {
  const node = asObject(value);
  if (node == null) return null;

  if (node.type === "number" && typeof node.value === "number") return node.value;

  if (node.type !== "length") return null;

  const length = asObject(asObject(node.value)?.value);
  if (length == null || typeof length.value !== "number") return null;

  if (length.unit === "px") return length.value;

  if (length.unit === "rem" || length.unit === "em") return length.value * MEDIA_EM_PX;

  return null;
}

function ratioText(value: unknown): string | null {
  const node = asObject(value);
  if (node?.type === "number" && typeof node.value === "number") return `${node.value}/1`;

  if (node?.type !== "ratio" || !Array.isArray(node.value)) return null;

  const [numerator, denominator] = node.value as unknown[];

  return typeof numerator === "number" && typeof denominator === "number" && denominator > 0 ? `${numerator}/${denominator}` : null;
}

function resolutionText(value: unknown): string | null {
  const resolution = asObject(asObject(value)?.value);
  const scale = DPPX_PER_UNIT.get(String(resolution?.type));
  if (scale === undefined || typeof resolution?.value !== "number") return null;

  return `${Math.round(resolution.value * scale * 10000) / 10000}dppx`;
}

const ATOM_VALUE_TEXT: ReadonlyMap<string, (value: unknown) => string | null> = new Map([
  ["aspect-ratio", ratioText],
  ["resolution", resolutionText],
]);

export function atomValueText(name: string, value: unknown): string | null {
  return ATOM_VALUE_TEXT.get(name)?.(value) ?? null;
}
