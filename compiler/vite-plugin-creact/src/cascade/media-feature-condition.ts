import {asObject} from "../values/lcss.js";
import {andConditions, notCondition, strictlyAbove, strictlyBelow} from "./conditions.js";
import {atomValueText, lengthPx} from "./media-feature-values.js";
import type {CrBound, CrCondition, CrRange} from "./types.js";

type CrComparison = "equal" | "less-than" | "less-than-equal" | "greater-than" | "greater-than-equal";

type CrBounds = readonly [min: CrBound, max: CrBound];

type CrFeature = Readonly<Record<string, unknown>>;

const DIMENSION_BOUNDS: ReadonlyMap<string, CrBounds> = new Map([
  ["width", ["minWidth", "maxWidth"]],
  ["height", ["minHeight", "maxHeight"]],
]);

const DISCRETE_VALUES: ReadonlyMap<string, ReadonlySet<string>> = new Map([
  ["prefers-color-scheme", new Set(["light", "dark"])],
  ["hover", new Set(["hover", "none"])],
  ["any-hover", new Set(["hover", "none"])],
  ["pointer", new Set(["fine", "coarse", "none"])],
  ["any-pointer", new Set(["fine", "coarse", "none"])],
  ["prefers-reduced-motion", new Set(["no-preference", "reduce"])],
  ["prefers-contrast", new Set(["no-preference", "more", "less", "custom"])],
  ["forced-colors", new Set(["none", "active"])],
  ["prefers-reduced-transparency", new Set(["no-preference", "reduce"])],
  ["orientation", new Set(["portrait", "landscape"])],
]);

const FLIPPED: Readonly<Record<CrComparison, CrComparison>> = {
  equal: "equal",
  "less-than": "greater-than",
  "less-than-equal": "greater-than-equal",
  "greater-than": "less-than",
  "greater-than-equal": "less-than-equal",
};

function featureName(raw: unknown): string {
  if (typeof raw === "string") return raw;

  const nested = asObject(raw)?.value;

  return typeof nested === "string" ? nested : "";
}

function dimensionCondition([min, max]: CrBounds, comparison: CrComparison, px: number): CrCondition {
  switch (comparison) {
    case "equal":
      return [{[min]: px, [max]: px}];
    case "greater-than-equal":
      return [{[min]: px}];
    case "greater-than":
      return [{[min]: strictlyAbove(px)}];
    case "less-than-equal":
      return [{[max]: px}];
    case "less-than":
      return [{[max]: strictlyBelow(px)}];
  }
}

function atomCondition(name: string, comparison: CrComparison, value: string): CrCondition {
  const atom = (feature: string): CrRange => ({features: [`${feature}: ${value}`]});
  switch (comparison) {
    case "equal":
      return [atom(name)];
    case "greater-than-equal":
      return [atom(`min-${name}`)];
    case "greater-than":
      return notCondition([atom(`max-${name}`)]);
    case "less-than-equal":
      return [atom(`max-${name}`)];
    case "less-than":
      return notCondition([atom(`min-${name}`)]);
  }
}

function comparisonCondition(name: string, comparison: CrComparison, value: unknown): CrCondition | null {
  const bounds = DIMENSION_BOUNDS.get(name);
  if (bounds) {
    const px = lengthPx(value);

    return px == null ? null : dimensionCondition(bounds, comparison, px);
  }

  const text = atomValueText(name, value);

  return text == null ? null : atomCondition(name, comparison, text);
}

function comparisonOf(raw: unknown): CrComparison | null {
  const operator = String(raw);

  return Object.hasOwn(FLIPPED, operator) ? (operator as CrComparison) : null;
}

function intervalCondition(feature: CrFeature, name: string): CrCondition | null {
  const startComparison = comparisonOf(feature.startOperator);
  const endComparison = comparisonOf(feature.endOperator);
  if (startComparison == null || endComparison == null || startComparison === "equal" || endComparison === "equal") return null;

  const start = comparisonCondition(name, FLIPPED[startComparison], feature.start);
  const end = comparisonCondition(name, endComparison, feature.end);

  return start && end ? andConditions(start, end) : null;
}

function identValue(feature: CrFeature): string | null {
  const value = asObject(feature.value);

  return value?.type === "ident" && typeof value.value === "string" ? value.value : null;
}

function discreteCondition(feature: CrFeature, name: string, values: ReadonlySet<string>): CrCondition | null {
  if (feature.type === "boolean") return [{features: [name]}];

  const value = feature.type === "plain" ? identValue(feature) : null;
  if (value == null || !values.has(value)) return null;

  return [{features: [`${name}: ${value}`]}];
}

function featureComparison(feature: CrFeature): CrComparison | null {
  if (feature.type === "plain") return "equal";

  return feature.type === "range" ? comparisonOf(feature.operator) : null;
}

export function featureCondition(raw: unknown): CrCondition | null {
  const feature = asObject(raw);
  if (feature == null) return null;

  const name = featureName(feature.name);
  const discrete = DISCRETE_VALUES.get(name);
  if (discrete) return discreteCondition(feature, name, discrete);

  if (feature.type === "interval") return intervalCondition(feature, name);

  const comparison = featureComparison(feature);

  return comparison == null ? null : comparisonCondition(name, comparison, feature.value);
}
