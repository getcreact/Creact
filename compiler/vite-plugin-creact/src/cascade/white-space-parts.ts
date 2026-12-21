import {TEXT_WRAP_MODE_PART, WHITE_SPACE_COLLAPSE_PART} from "../emit/white-space.js";
import type {CrEffectValue} from "./declaration-effect.js";

interface CrWhiteSpaceHalves {
  readonly collapse: string;
  readonly mode: string;
}

const WHITE_SPACE_HALVES: ReadonlyMap<string, CrWhiteSpaceHalves> = new Map([
  ["normal", {collapse: "collapse", mode: "wrap"}],
  ["nowrap", {collapse: "collapse", mode: "nowrap"}],
  ["pre", {collapse: "preserve", mode: "nowrap"}],
  ["pre-wrap", {collapse: "preserve", mode: "wrap"}],
  ["pre-line", {collapse: "preserve-breaks", mode: "wrap"}],
  ["break-spaces", {collapse: "break-spaces", mode: "wrap"}],
]);

const NOWRAP_WHITE_SPACE: ReadonlyMap<string, string> = new Map([
  ["collapse", "nowrap"],
  ["preserve", "pre"],
  ["preserve-breaks", "pre-line"],
  ["break-spaces", "pre"],
]);

const WRAP_WHITE_SPACE: ReadonlyMap<string, string> = new Map([
  ["collapse", "normal"],
  ["preserve", "pre-wrap"],
  ["preserve-breaks", "pre-line"],
  ["break-spaces", "break-spaces"],
]);

const INITIAL_HALVES: CrWhiteSpaceHalves = {collapse: "collapse", mode: "wrap"};

function halvesOf(whiteSpace: CrEffectValue | undefined): CrWhiteSpaceHalves {
  return (typeof whiteSpace === "string" && WHITE_SPACE_HALVES.get(whiteSpace)) || INITIAL_HALVES;
}

function whiteSpaceOf({collapse, mode}: CrWhiteSpaceHalves): string {
  const byCollapse = mode === "nowrap" ? NOWRAP_WHITE_SPACE : WRAP_WHITE_SPACE;

  return byCollapse.get(collapse) ?? "normal";
}

function partOf(effect: ReadonlyMap<string, CrEffectValue>, part: string): string | undefined {
  const value = effect.get(part);

  return typeof value === "string" ? value : undefined;
}

export function hasWhiteSpacePart(effect: ReadonlyMap<string, CrEffectValue>): boolean {
  return effect.has(WHITE_SPACE_COLLAPSE_PART) || effect.has(TEXT_WRAP_MODE_PART);
}

export function foldWhiteSpaceParts(effect: ReadonlyMap<string, CrEffectValue>, earlier: CrEffectValue | undefined): Map<string, CrEffectValue> {
  const halves = halvesOf(earlier);
  const folded = new Map(effect);
  folded.delete(WHITE_SPACE_COLLAPSE_PART);
  folded.delete(TEXT_WRAP_MODE_PART);
  folded.set(
    "whiteSpace",
    whiteSpaceOf({
      collapse: partOf(effect, WHITE_SPACE_COLLAPSE_PART) ?? halves.collapse,
      mode: partOf(effect, TEXT_WRAP_MODE_PART) ?? halves.mode,
    }),
  );

  return folded;
}
