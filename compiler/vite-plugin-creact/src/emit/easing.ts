import {asArray, asObject, typeTag} from "../values/lcss.js";
import {numberText, percentText} from "../values/number-format.js";
import {stripWhitespaceTokens} from "../values/tokens.js";
import {allOrNull} from "./support.js";
import type {CrNode} from "../values/types.js";

const KEYWORD_EASINGS: ReadonlySet<string> = new Set(["linear", "ease", "ease-in", "ease-out", "ease-in-out", "step-start", "step-end"]);

const STEP_POSITIONS: Readonly<Record<string, string>> = {
  start: "jump-start",
  end: "jump-end",
  "jump-start": "jump-start",
  "jump-end": "jump-end",
  "jump-none": "jump-none",
  "jump-both": "jump-both",
};

export function cubicBezierText(points: readonly number[]): string {
  return `cubic-bezier(${points.map(numberText).join(", ")})`;
}

function cubicBezierNodeText(node: CrNode): string | null {
  const points = [node.x1, node.y1, node.x2, node.y2];

  return points.every((point): point is number => typeof point === "number") ? cubicBezierText(points) : null;
}

function stepsText(node: CrNode): string | null {
  const count = node.count;
  const position = STEP_POSITIONS[typeTag(node.position) || "end"];
  if (typeof count !== "number" || !Number.isInteger(count) || count < 1 || position == null) {
    return null;
  }

  if (position === "jump-none" && count < 2) return null;

  return position === "jump-end" ? `steps(${count})` : `steps(${count}, ${position})`;
}

export function easingText(value: unknown): string | null {
  if (typeof value === "string") return KEYWORD_EASINGS.has(value) ? value : null;

  const node = asObject(value);
  if (node == null) return null;

  const type = typeTag(node);
  if (KEYWORD_EASINGS.has(type)) return type;

  if (type === "steps") return stepsText(node);

  return type === "cubic-bezier" ? cubicBezierNodeText(node) : null;
}

interface CrRawToken {
  readonly type: string;
  readonly value: unknown;
}

function rawToken(token: unknown): CrRawToken | null {
  const node = asObject(token);
  const inner = node?.type === "token" ? asObject(node.value) : null;

  return inner == null ? null : {type: typeTag(inner), value: inner.value};
}

function numberTokenText(token: CrRawToken | null | undefined): string | null {
  return token?.type === "number" && typeof token.value === "number" ? numberText(token.value) : null;
}

function percentTokenText(token: CrRawToken | null): string | null {
  return token?.type === "percentage" && typeof token.value === "number" ? percentText(token.value) : null;
}

function outputFirst(tokens: readonly (CrRawToken | null)[]): (CrRawToken | null)[] {
  if (numberTokenText(tokens[0]) !== null) return [...tokens];

  return [...tokens.slice(-1), ...tokens.slice(0, -1)];
}

function linearStopText(tokens: readonly unknown[]): string | null {
  const [output, ...inputs] = outputFirst(tokens.map(rawToken));
  if (inputs.length > 2) return null;

  const texts = allOrNull([numberTokenText(output), ...inputs.map(percentTokenText)]);

  return texts == null ? null : texts.join(" ");
}

function splitOnCommas(tokens: readonly unknown[]): unknown[][] {
  const groups: unknown[][] = [[]];
  for (const token of tokens) {
    if (rawToken(token)?.type === "comma") groups.push([]);
    else groups.at(-1)?.push(token);
  }

  return groups;
}

export function linearArguments(token: unknown): unknown[] | null {
  const node = asObject(token);
  const call = node?.type === "function" ? asObject(node.value) : null;

  return call?.name === "linear" ? stripWhitespaceTokens(asArray(call.arguments) ?? []) : null;
}

export function linearFunctionText(argumentTokens: readonly unknown[]): string | null {
  const stops = splitOnCommas(argumentTokens);
  const texts = stops.length < 2 ? null : allOrNull(stops.map(linearStopText));

  return texts == null ? null : `linear(${texts.join(", ")})`;
}
