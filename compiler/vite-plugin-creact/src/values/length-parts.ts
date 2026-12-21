import {effectNum} from "./number-format.js";
import type {CrQuantity, CrViewportTerm} from "./types.js";

type CrLengthTerm = "percent" | CrViewportTerm | "px";

type CrLengthParts = Record<CrLengthTerm, number>;

const VIEWPORT_TERMS: readonly CrViewportTerm[] = ["vw", "vh", "vmin", "vmax"];

export const SCALED_TERMS: readonly ("percent" | CrViewportTerm)[] = ["percent", ...VIEWPORT_TERMS];

const LENGTH_TERMS: readonly CrLengthTerm[] = [...SCALED_TERMS, "px"];

const NO_PARTS: Readonly<CrLengthParts> = {percent: 0, vw: 0, vh: 0, vmin: 0, vmax: 0, px: 0};

export function lengthParts(quantity: CrQuantity): CrLengthParts | null {
  if (quantity.kind === "px") return {...NO_PARTS, px: quantity.value};

  if (quantity.kind === "percent") return {...NO_PARTS, percent: quantity.value};

  if (quantity.kind !== "mixed") return null;

  const parts: CrLengthParts = {...NO_PARTS, px: quantity.value};
  for (const term of SCALED_TERMS) parts[term] = quantity[term] ?? 0;

  return parts;
}

export function fromLengthParts(parts: CrLengthParts): CrQuantity {
  if (VIEWPORT_TERMS.every((term) => parts[term] === 0)) {
    if (parts.percent === 0) return {kind: "px", value: parts.px};

    if (parts.px === 0) return {kind: "percent", value: parts.percent};
  }

  const quantity: CrQuantity = {kind: "mixed", value: parts.px};
  for (const term of SCALED_TERMS) if (parts[term] !== 0) quantity[term] = parts[term];

  return quantity;
}

export function addParts(left: CrLengthParts, right: CrLengthParts): CrLengthParts {
  const sum = {...left};
  for (const term of LENGTH_TERMS) sum[term] = left[term] + right[term];

  return sum;
}

export function viewportQuantity(value: number, term: CrViewportTerm): CrQuantity {
  return fromLengthParts({...NO_PARTS, [term]: value});
}

function termText(value: number, term: CrLengthTerm): string {
  return `${effectNum(value)}${term === "percent" ? "%" : term}`;
}

function mixedText(parts: CrLengthParts): string {
  const [first, ...rest] = LENGTH_TERMS.filter((term) => parts[term] !== 0);
  if (first == null) return "0px";

  if (rest.length === 0) return termText(parts[first], first);

  const body = rest.map((term) => `${parts[term] < 0 ? "-" : "+"} ${termText(Math.abs(parts[term]), term)}`).join(" ");

  return `calc(${termText(parts[first], first)} ${body})`;
}

export function quantityText(quantity: CrQuantity): string {
  if (quantity.kind === "expr") return quantity.text ?? "0px";

  if (quantity.kind === "number") return effectNum(quantity.value);

  if (quantity.kind === "px") return termText(quantity.value, "px");

  if (quantity.kind === "percent") return termText(quantity.value, "percent");

  const parts = lengthParts(quantity);

  return parts == null ? "0px" : mixedText(parts);
}
