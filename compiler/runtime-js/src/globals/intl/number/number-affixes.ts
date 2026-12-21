import type {Part} from "../types.js";
import {pickForm} from "./number-locale.js";
import type {NumberFormatSpec, NumberLocale, OuterAffixes, UnitSpecs} from "./types.js";

export enum PatternIndex {
  Decimal = 0,
  Percent = 1,
  Currency = 2,
  Accounting = 3,
  CurrencyName = 4,
  CompactPercent = 5,
}

const PER_SEPARATOR = "-per-";

export function affixParts(text: string, type: string): Part[] {
  if (text === "") return [];
  const start = text.length - text.trimStart().length;
  if (start === text.length) return [{type: "literal", value: text}];
  const end = text.trimEnd().length;
  const out: Part[] = [];
  if (start > 0) out.push({type: "literal", value: text.slice(0, start)});
  out.push({type, value: text.slice(start, end)});
  if (end < text.length) out.push({type: "literal", value: text.slice(end)});

  return out;
}

function fallbackUnitSpecs(unit: string): UnitSpecs {
  return [`{0} ${unit}`, `{0} ${unit}`];
}

function singularName(spec: string): string {
  return pickForm(spec, "one").replace("{0}", "").trim();
}

function perUnitSpec(data: NumberLocale, numerator: UnitSpecs, denominator: string, denominatorSpecs: UnitSpecs, width: 0 | 1): string {
  const perPattern = data.perUnit(denominator, width) || (data.perPatterns[width] ?? data.perPatterns[0] ?? "").replace("{1}", singularName(denominatorSpecs[width]));

  return numerator[width]
    .split("|")
    .map((form, index) => (index === 0 ? perPattern.replace("{0}", form) : form[0] + perPattern.replace("{0}", form.slice(1))))
    .join("|");
}

function perUnitSpecs(data: NumberLocale, numerator: string, denominator: string): UnitSpecs {
  const numeratorSpecs = data.unit(numerator) ?? fallbackUnitSpecs(numerator);
  const denominatorSpecs = data.unit(denominator) ?? fallbackUnitSpecs(denominator);
  const build = (width: 0 | 1): string => {
    if (numerator === "percent" && width > 0) return numeratorSpecs[width];

    return perUnitSpec(data, numeratorSpecs, denominator, denominatorSpecs, width);
  };

  return [build(0), build(1)];
}

function unitSpecs(data: NumberLocale, unit: string): UnitSpecs {
  const own = data.unit(unit) ?? data.compound(unit);
  if (own) return own;
  const per = unit.indexOf(PER_SEPARATOR);
  if (per < 0) return fallbackUnitSpecs(unit);

  return perUnitSpecs(data, unit.slice(0, per), unit.slice(per + PER_SEPARATOR.length));
}

function outerUnit(spec: string): OuterAffixes {
  return (category) => {
    const form = pickForm(spec, category);
    const at = form.indexOf("{0}");

    return [affixParts(form.slice(0, at), "unit"), affixParts(form.slice(at + 3), "unit")];
  };
}

function currencyNamePiece(text: string, name: string): Part[] {
  const at = text.indexOf("{1}");
  if (at < 0) return text ? [{type: "literal", value: text}] : [];
  const out: Part[] = [];
  if (at > 0) out.push({type: "literal", value: text.slice(0, at)});
  out.push({type: "currency", value: name});
  if (at + 3 < text.length) out.push({type: "literal", value: text.slice(at + 3)});

  return out;
}

function outerCurrencyName(data: NumberLocale, code: string): OuterAffixes {
  const nameSpec = data.currency(code)[2];

  return (category) => {
    const form = pickForm(data.currencyUnit, category);
    const name = pickForm(nameSpec, category);
    const at = form.indexOf("{0}");

    return [currencyNamePiece(form.slice(0, at), name), currencyNamePiece(form.slice(at + 3), name)];
  };
}

export function isPercentUnit(spec: NumberFormatSpec): boolean {
  return spec.style === "unit" && spec.unit === "percent" && spec.unitDisplay !== "long";
}

export function outerAffixesFor(spec: NumberFormatSpec, data: NumberLocale): OuterAffixes | undefined {
  switch (spec.style) {
    case "unit": {
      if (isPercentUnit(spec)) return undefined;
      const [long, short] = unitSpecs(data, spec.unit);

      return outerUnit(spec.unitDisplay === "long" ? long : short);
    }
    case "percent":
      return spec.notation === "compact" ? outerUnit(data.patterns[PatternIndex.CompactPercent] || "{0}%") : undefined;
    case "currency":
      return spec.currencyDisplay === "name" ? outerCurrencyName(data, spec.currency) : undefined;
    default:
      return undefined;
  }
}
