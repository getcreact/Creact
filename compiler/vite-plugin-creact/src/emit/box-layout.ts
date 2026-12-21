import {asArray, asObject} from "../values/lcss.js";
import {kebabToCamel} from "./prop-tables.js";
import {dropUnrecognized, emitKeywordOrTypeProperty} from "./support.js";
import type {CrPropertyEmitterTable} from "./types.js";
import type {CrEmitContext} from "../types.js";

function ratioValue(ratio: readonly unknown[] | null): number | null {
  const [numerator, denominator] = ratio ?? [];
  if (typeof numerator !== "number" || typeof denominator !== "number" || denominator === 0) return null;

  return numerator / denominator;
}

function emitAspectRatio(context: CrEmitContext, property: string, value: unknown): void {
  if (typeof value === "number") {
    context.out.aspectRatio = value;

    return;
  }

  const node = asObject(value);
  const ratio = ratioValue(asArray(node?.ratio));
  if (ratio != null) {
    context.out.aspectRatio = ratio;

    return;
  }

  if (node?.auto === true) {
    context.out.aspectRatio = "auto";

    return;
  }

  dropUnrecognized(context, property);
}

function emitOverflowAxes(context: CrEmitContext, node: Readonly<Record<string, unknown>>): void {
  if (typeof node.x === "string" && node.x === node.y) {
    context.out.overflow = node.x;

    return;
  }

  if (typeof node.x === "string") context.out.overflowX = node.x;

  if (typeof node.y === "string") context.out.overflowY = node.y;
}

function emitOverflow(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  if (property === "overflow" && node != null && "x" in node) {
    emitOverflowAxes(context, node);

    return;
  }

  const keyword = typeof value === "string" ? value : node?.value;
  if (typeof keyword !== "string") {
    dropUnrecognized(context, property);

    return;
  }

  context.out[kebabToCamel(property)] = keyword;
}

function emitZIndex(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  const zIndex = typeof value === "number" ? value : node?.type === "auto" ? "auto" : node?.value;
  if (typeof zIndex !== "number" && zIndex !== "auto") {
    dropUnrecognized(context, property);

    return;
  }

  context.out.zIndex = zIndex;
}

export const BOX_LAYOUT_EMITTERS: CrPropertyEmitterTable = {
  "aspect-ratio": emitAspectRatio,
  overflow: emitOverflow,
  "overflow-x": emitOverflow,
  "overflow-y": emitOverflow,
  "z-index": emitZIndex,
  position: emitKeywordOrTypeProperty,
};
