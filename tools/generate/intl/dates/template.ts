import {PROBE_DAYS, PROBE_HOURS, PROBE_MONTHS, PROBES, WIDTHS} from "./constants.ts";
import {dateParts, normalizeSpaces, quoteLiteral} from "./parts.ts";
import type {Names, Preference, Width, WidthLists} from "./types.ts";

const TEXT_LENGTHS: Readonly<Record<string, number>> = {long: 4, short: 3, narrow: 5};
const ERA_WIDTHS: readonly Width[] = ["short", "long", "narrow"];
const ERA_TOKENS: Readonly<Record<Width, string>> = {short: "G", long: "GGGG", narrow: "GGGGG"};
const NUMERIC_LETTERS: Readonly<Record<string, string>> = {day: "d", minute: "m", second: "s"};

interface TextLetters {
  readonly format: string;
  readonly standalone: string;
}

function numericToken(letter: string, values: readonly string[]): string {
  return values.some((value) => value.length === 2 && value[0] === "0") ? letter + letter : letter;
}

function textToken(values: readonly string[], indexes: readonly number[], format: WidthLists, standalone: WidthLists, letters: TextLetters, prefer: string | undefined): string {
  const matches: string[] = [];
  for (const width of WIDTHS) {
    const length = TEXT_LENGTHS[width] ?? 0;
    if (values.every((value, i) => format[width][indexes[i] ?? -1] === value)) matches.push(letters.format.repeat(length));
    if (values.every((value, i) => standalone[width][indexes[i] ?? -1] === value)) matches.push(letters.standalone.repeat(length));
  }
  const preferred = prefer ? matches.filter((match) => match.length === TEXT_LENGTHS[prefer]) : [];
  const token = (preferred.length ? preferred : matches)[0];
  if (token === undefined) throw new Error(`text ${values}`);

  return token;
}

function eraToken(value: string | undefined, names: Names, prefer: string | undefined): string {
  const widths = ERA_WIDTHS.filter((width) => names.era[width][1] === value);
  const width = widths.find((candidate) => candidate === prefer) ?? widths[0];
  if (width === undefined) throw new Error(`era ${value}`);

  return ERA_TOKENS[width];
}

function isFlexiblePeriod(values: readonly string[], names: Names): boolean {
  const ampm = (i: number) => names.ampm[(PROBE_HOURS[i] ?? 0) < 12 ? 0 : 1];

  return values.every((value, i) => value === names.flexible[PROBE_HOURS[i] ?? 0]) && values.some((value, i) => value !== ampm(i));
}

function first(values: readonly string[]): string {
  return values[0] ?? "";
}

function templateToken(part: Intl.DateTimeFormatPart, values: readonly string[], options: Intl.DateTimeFormatOptions, names: Names, prefer: Preference): string {
  switch (part.type) {
    case "literal":
      return quoteLiteral(part.value);
    case "month":
      return /^\d+$/.test(first(values)) ? numericToken("M", values) : textToken(values, PROBE_MONTHS, names.monthFormat, names.monthStand, {format: "M", standalone: "L"}, prefer.month);
    case "weekday":
      return textToken(values, PROBE_DAYS, names.dayFormat, names.dayStand, {format: "E", standalone: "c"}, prefer.weekday);
    case "era":
      return eraToken(values[0], names, prefer.era);
    case "year":
      return first(values).length === 2 ? "yy" : "y";
    case "day":
    case "minute":
    case "second":
      return numericToken(NUMERIC_LETTERS[part.type] ?? "", values);
    case "hour":
      return numericToken(values[1] === "3" || values[1] === "03" ? "h" : "H", values);
    case "fractionalSecond":
      return "S".repeat(first(values).length);
    case "dayPeriod":
      return options.dayPeriod || isFlexiblePeriod(values, names) ? "B" : "a";
    case "timeZoneName":
      return options.timeStyle === "full" || options.timeZoneName === "long" ? "zzzz" : "z";
    default:
      throw new Error(`unexpected part ${part.type}`);
  }
}

function partTypes(parts: readonly Intl.DateTimeFormatPart[]): string {
  return parts.map((part) => part.type).join(",");
}

export function template(locale: string, options: Intl.DateTimeFormatOptions, names: Names, prefer: Preference = {}): string {
  const runs = PROBES.map((time) => dateParts(locale, options, time));
  const [firstRun = []] = runs;
  if (!runs.every((run) => partTypes(run) === partTypes(firstRun))) throw new Error(`unstable parts ${locale} ${JSON.stringify(options)}`);

  return firstRun
    .map((part, i) =>
      templateToken(
        part,
        runs.map((run) => normalizeSpaces(run[i]?.value ?? "")),
        options,
        names,
        prefer,
      ),
    )
    .join("");
}
