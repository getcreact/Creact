import {type CrViewportTest, parseMediaQuery} from "../reconciler/style/media-query.js";

interface CrParsedMediaList {
  readonly media: string;
  readonly test: CrViewportTest;
}

const PX_PER_EM = 16;
const ALWAYS: CrViewportTest = () => true;
const NEVER: CrViewportTest = () => false;
const MATCHING_TYPES: ReadonlySet<string> = new Set(["all", "screen"]);
const RESERVED_TYPES: ReadonlySet<string> = new Set(["not", "and", "or", "only", "layer"]);
const RANGE_FEATURES: ReadonlySet<string> = new Set(["width", "height", "aspect-ratio", "resolution"]);
const NAME_FIRST = /^\(\s*([a-z-]+)\s*(<=|>=|<|>|=)\s*([^<>=()]+?)\s*\)$/;
const VALUE_FIRST = /^\(\s*([^<>=()]+?)\s*(<=|>=|<|>|=)\s*([a-z-]+)\s*\)$/;
const BETWEEN = /^\(\s*([^<>=()]+?)\s*(<=|<|>=|>)\s*([a-z-]+)\s*(<=|<|>=|>)\s*([^<>=()]+?)\s*\)$/;
const FLIPPED: Readonly<Record<string, string>> = {
  "<": ">",
  "<=": ">=",
  ">": "<",
  ">=": "<=",
  "=": "=",
};

function rangeFeature(name: string, operator: string, value: string): string {
  switch (operator) {
    case ">=":
      return `(min-${name}: ${value})`;
    case "<=":
      return `(max-${name}: ${value})`;
    case ">":
      return `(not (max-${name}: ${value}))`;
    case "<":
      return `(not (min-${name}: ${value}))`;
    default:
      return `(min-${name}: ${value}) and (max-${name}: ${value})`;
  }
}

function rewriteRange(feature: string): string {
  const nameFirst = NAME_FIRST.exec(feature);
  if (nameFirst && RANGE_FEATURES.has(nameFirst[1])) {
    const [, name, operator, value] = nameFirst;

    return rangeFeature(name, operator, value);
  }
  const valueFirst = VALUE_FIRST.exec(feature);
  if (valueFirst && RANGE_FEATURES.has(valueFirst[3])) {
    const [, value, operator, name] = valueFirst;

    return rangeFeature(name, FLIPPED[operator], value);
  }
  const between = BETWEEN.exec(feature);
  if (between && RANGE_FEATURES.has(between[3]) && between[2][0] === between[4][0]) {
    const [, low, lowOperator, name, highOperator, high] = between;

    return `${rangeFeature(name, FLIPPED[lowOperator], low)} and ${rangeFeature(name, highOperator, high)}`;
  }

  return feature;
}

function emToPx(text: string): string {
  return text.replace(/(\d*\.?\d+)r?em\b/g, (_, amount: string) => `${Number(amount) * PX_PER_EM}px`);
}

function parseCondition(condition: string): CrViewportTest | null {
  const features = condition.split(/\s+and\s+/).map((feature) => rewriteRange(emToPx(feature.trim())));

  return parseMediaQuery(features.join(" and "));
}

function parseTyped(query: string): CrViewportTest | null {
  const typed = /^([a-z][a-z0-9-]*)(?:\s+and\s+(.+))?$/.exec(query);
  if (!typed || RESERVED_TYPES.has(typed[1])) return null;
  const condition = typed[2] === undefined ? ALWAYS : parseCondition(typed[2]);
  if (!condition) return null;

  return MATCHING_TYPES.has(typed[1]) ? condition : NEVER;
}

function parseQuery(query: string): CrViewportTest | null {
  const modifier = /^(not|only)\s+(.*)$/.exec(query);
  const rest = modifier ? modifier[2] : query;
  const parenthesized = rest.startsWith("(");
  if (parenthesized && modifier?.[1] === "only") return null;
  const test = parenthesized ? parseCondition(rest) : parseTyped(rest);
  if (!test) return null;

  return modifier?.[1] === "not" ? (values) => !test(values) : test;
}

function splitList(text: string): string[] {
  const parts: string[] = [];
  let depth = 0;
  let start = 0;
  for (let index = 0; index < text.length; index++) {
    const character = text[index];
    if (character === "(") depth++;
    else if (character === ")") depth = Math.max(0, depth - 1);
    else if (character === "," && depth === 0) {
      parts.push(text.slice(start, index));
      start = index + 1;
    }
  }
  parts.push(text.slice(start));

  return parts;
}

function normalizeQuery(query: string): string {
  return query
    .toLowerCase()
    .replace(/\s+/g, " ")
    .replace(/\(\s+/g, "(")
    .replace(/\s+\)/g, ")")
    .replace(/\s*:\s*/g, ": ")
    .trim();
}

export default function parseMediaList(text: string): CrParsedMediaList {
  if (text.trim() === "") return {media: "", test: ALWAYS};

  const media: string[] = [];
  const tests: CrViewportTest[] = [];
  for (const part of splitList(text)) {
    const query = normalizeQuery(part);
    const test = query === "" ? null : parseQuery(query);
    media.push(test ? query : "not all");
    if (test) tests.push(test);
  }

  return {media: media.join(", "), test: (values) => tests.some((test) => test(values))};
}
