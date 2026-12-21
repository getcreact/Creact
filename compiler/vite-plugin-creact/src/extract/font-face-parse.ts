import {type Rule, transform} from "lightningcss";

import {BOLD_FONT_WEIGHT, NORMAL_FONT_WEIGHT, clampFontWeight} from "../emit/font-weight.js";
import {asArray, asObject} from "../values/lcss.js";
import type {CrFontFace, CrFontFaceSource} from "./types.js";

function faceWeight(value: unknown): number {
  const node = asObject(value);
  const inner = asObject(node?.type === "absolute" ? node.value : node);
  if (inner?.type === "bold") return BOLD_FONT_WEIGHT;

  if (inner?.type === "weight" && typeof inner.value === "number") return clampFontWeight(inner.value);

  return NORMAL_FONT_WEIGHT;
}

function weightRange(value: unknown): [number, number] {
  const pair = asArray(value);
  if (pair == null || pair.length === 0) return [NORMAL_FONT_WEIGHT, NORMAL_FONT_WEIGHT];

  const first = faceWeight(pair[0]);
  const second = faceWeight(pair[1] ?? pair[0]);

  return [Math.min(first, second), Math.max(first, second)];
}

function faceStyle(value: unknown): CrFontFace["style"] {
  const type = asObject(value)?.type;

  return type === "italic" || type === "oblique" ? type : "normal";
}

function faceSources(value: unknown): CrFontFaceSource[] {
  const sources: CrFontFaceSource[] = [];
  for (const entry of asArray(value) ?? []) {
    const node = asObject(entry);
    if (node?.type === "local" && typeof node.value === "string") {
      sources.push({local: node.value});
      continue;
    }

    const url = asObject(asObject(node?.value)?.url)?.url;
    if (node?.type === "url" && typeof url === "string") sources.push({url});
  }

  return sources;
}

function unicodeRanges(value: unknown): [number, number][] {
  const ranges: [number, number][] = [];
  for (const entry of asArray(value) ?? []) {
    const range = asObject(entry);
    if (typeof range?.start === "number" && typeof range.end === "number") {
      ranges.push([range.start, range.end]);
    }
  }

  return ranges;
}

function lastDescriptor(properties: readonly unknown[], type: string): unknown {
  let value: unknown;
  for (const entry of properties) {
    const property = asObject(entry);
    if (property?.type === type) value = property.value;
  }

  return value;
}

function fontFace(properties: readonly unknown[]): CrFontFace | null {
  const family = lastDescriptor(properties, "font-family");
  const src = faceSources(lastDescriptor(properties, "source"));
  if (typeof family !== "string" || family.length === 0 || src.length === 0) return null;

  const ranges = unicodeRanges(lastDescriptor(properties, "unicode-range"));

  return {
    family,
    weight: weightRange(lastDescriptor(properties, "font-weight")),
    style: faceStyle(lastDescriptor(properties, "font-style")),
    src,
    ...(ranges.length > 0 && {unicodeRange: ranges}),
  };
}

function collectFaces(rules: readonly Rule[], faces: CrFontFace[]): void {
  for (const rule of rules) {
    if (rule.type === "font-face") {
      const face = fontFace(rule.value.properties);
      if (face) faces.push(face);

      continue;
    }

    if (rule.type === "media" || rule.type === "supports" || rule.type === "layer-block") {
      collectFaces(rule.value.rules, faces);
    }
  }
}

export function parseFontFaces(source: string, id = "fonts.css"): CrFontFace[] {
  if (!source.includes("@font-face")) return [];

  let rules: Rule[] = [];
  try {
    transform({
      filename: id,
      code: Buffer.from(source),
      errorRecovery: true,
      visitor: {
        StyleSheet(stylesheet) {
          rules = stylesheet.rules;

          return undefined;
        },
      },
    });
  } catch {
    return [];
  }

  const faces: CrFontFace[] = [];
  collectFaces(rules, faces);

  return faces;
}
