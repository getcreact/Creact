import {CSS_WIDE_KEYWORDS} from "./css-wide-keywords.js";
import {asArray, asObject, asString} from "../values/lcss.js";
import {numberText, timeText} from "../values/number-format.js";
import {easingText} from "./easing.js";
import {allOrNull} from "./support.js";
import type {CrTimingKind} from "./types.js";
import type {CrNode} from "../values/types.js";

function propertyIdText(node: CrNode): string | null {
  if (node.property !== "custom") return typeof node.property === "string" ? node.property : null;

  const custom = asObject(node.value);

  return typeof custom?.name === "string" ? custom.name : null;
}

function transitionPropertyText(value: unknown): string | null {
  const node = asObject(value);
  const name = node == null ? value : propertyIdText(node);

  return typeof name === "string" && !CSS_WIDE_KEYWORDS.has(name) ? name : null;
}

function animationNameText(value: unknown): string | null {
  const node = asObject(value);
  if (node?.type === "none") return "none";

  return typeof node?.value === "string" ? node.value : null;
}

function iterationCountText(value: unknown): string | null {
  const node = asObject(value);
  if (node?.type === "infinite") return "infinite";

  return typeof node?.value === "number" && node.value >= 0 ? numberText(node.value) : null;
}

export const TRANSITION: CrTimingKind = {
  category: "transition",
  fields: {
    property: {initial: "all", read: transitionPropertyText},
    duration: {initial: "0s", read: timeText},
    timingFunction: {initial: "ease", read: easingText},
    delay: {initial: "0s", read: timeText},
  },
};

export const ANIMATION: CrTimingKind = {
  category: "animation",
  fields: {
    name: {initial: "none", read: animationNameText},
    duration: {initial: "0s", read: timeText},
    timingFunction: {initial: "ease", read: easingText},
    delay: {initial: "0s", read: timeText},
    iterationCount: {initial: "1", read: iterationCountText},
    direction: {initial: "normal", read: asString},
    fillMode: {initial: "none", read: asString},
    playState: {initial: "running", read: asString},
  },
};

function timingFieldKey(kind: CrTimingKind, field: string): string {
  return `${kind.category}${field.charAt(0).toUpperCase()}${field.slice(1)}`;
}

export function timingFieldProperty(kind: CrTimingKind, field: string): string {
  return `${kind.category}-${field.replace(/[A-Z]/g, (letter) => `-${letter.toLowerCase()}`)}`;
}

function listText(texts: readonly (string | null)[] | undefined): string | null {
  const present = allOrNull(texts);

  return present == null || present.length === 0 ? null : present.join(", ");
}

export function timingLonghandOut(kind: CrTimingKind, field: string, value: unknown): Record<string, string> | null {
  const read = kind.fields[field]?.read;
  if (read === undefined) return null;

  const text = listText(asArray(value)?.map(read));

  return text == null ? null : {[timingFieldKey(kind, field)]: text};
}

export function timingShorthandOut(kind: CrTimingKind, value: unknown): Record<string, string> | null {
  const items = allOrNull(asArray(value)?.map(asObject));
  if (items == null) return null;

  const out: Record<string, string> = {};
  for (const [field, {initial, read}] of Object.entries(kind.fields)) {
    const text = listText(items.map((node) => (node[field] == null ? initial : read(node[field]))));
    if (text == null) return null;

    out[timingFieldKey(kind, field)] = text;
  }

  return out;
}

export function firstListItem(text: string): string {
  let depth = 0;
  for (let index = 0; index < text.length; index++) {
    const character = text[index];
    if (character === "(") depth++;
    else if (character === ")") depth--;
    else if (character === "," && depth === 0) return text.slice(0, index).trim();
  }

  return text.trim();
}
