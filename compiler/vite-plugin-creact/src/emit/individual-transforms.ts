import {asObject} from "../values/lcss.js";
import {lcssAngleToDeg} from "../values/units.js";
import {effectNum, numberText} from "../values/number-format.js";
import {KEYWORD_PERCENT} from "../values/position.js";
import {zAxisRotationDeg} from "../values/transform-functions.js";
import {serialized, unsupported} from "../values/serialized.js";
import {serializedEmitter, valueEmitter} from "./support.js";
import type {CrPropertyEmitterTable} from "./types.js";
import type {CrEmitContext} from "../types.js";
import type {CrNode, CrSerialized} from "../values/types.js";
import {transformLengthText} from "../values/length-quantity.js";

const UNRECOGNIZED = unsupported("unrecognized value");

function translateText(value: unknown, context: CrEmitContext): CrSerialized {
  if (value === "none") return serialized("none");

  const node = asObject(value);
  if (node == null) return UNRECOGNIZED;

  const [x, y, z] = [node.x, node.y, node.z].map((axis) => transformLengthText(axis, context.conv));
  if (x == null || y == null || z == null) return UNRECOGNIZED;

  const flat = z === "0px";

  return flat ? serialized(`${x} ${y}`) : unsupported("only 2D translations are supported");
}

function rotateText(value: unknown): CrSerialized {
  if (value === "none") return serialized("none");

  const node = asObject(value);
  const angle = lcssAngleToDeg(node?.angle);
  if (node == null || angle == null) return UNRECOGNIZED;

  const zAngle = zAxisRotationDeg(node.x, node.y, node.z, angle);

  return zAngle == null ? unsupported("only rotation about the z axis is supported") : serialized(`${effectNum(zAngle)}deg`);
}

function scaleFactor(axis: unknown): number | null {
  const node = asObject(axis);

  return typeof node?.value === "number" ? node.value : null;
}

function scaleText(value: unknown): CrSerialized {
  if (value === "none") return serialized("none");

  const node = asObject(value);
  if (node == null) return UNRECOGNIZED;

  const [x, y, z] = [node.x, node.y, node.z].map(scaleFactor);
  if (x == null || y == null || z == null) return UNRECOGNIZED;

  if (z !== 1) return unsupported("only 2D scales are supported");

  return serialized(x === y ? numberText(x) : `${numberText(x)} ${numberText(y)}`);
}

function originComponent(axis: unknown, context: CrEmitContext): string | null {
  const node = asObject(axis);
  if (node == null) return null;

  if (node.type === "center") return "50%";

  if (node.type === "length") return transformLengthText(node.value, context.conv);

  const percent = node.type === "side" ? KEYWORD_PERCENT[String(node.side)] : undefined;

  return percent === undefined ? null : `${percent}%`;
}

function sideOffsets(node: CrNode): unknown[] {
  return [node.x, node.y].map((axis) => asObject(axis)?.offset).filter((offset) => offset != null);
}

function originText(value: unknown, context: CrEmitContext): string | null {
  const node = asObject(value);
  if (node == null || sideOffsets(node).length > 1) return null;

  const x = originComponent(node.x, context);
  const y = originComponent(node.y, context);

  return x == null || y == null ? null : `${x} ${y}`;
}

function originZText(value: unknown, context: CrEmitContext): string | null {
  const node = asObject(value);
  const offsets = node == null ? [] : sideOffsets(node);

  return offsets.length === 1 ? transformLengthText(offsets[0], context.conv) : null;
}

const emitOriginXY = valueEmitter("transformOrigin", originText);

function emitTransformOrigin(context: CrEmitContext, property: string, value: unknown): void {
  emitOriginXY(context, property, value);

  const z = originZText(value, context);
  if (z !== null && z !== "0px") {
    context.drop("unsupported-value", `${property}: the z offset ${z} is not supported`);
  }
}

export const INDIVIDUAL_TRANSFORM_EMITTERS: CrPropertyEmitterTable = {
  translate: serializedEmitter("translate", translateText),
  rotate: serializedEmitter("rotate", rotateText),
  scale: serializedEmitter("scale", scaleText),
  "transform-origin": emitTransformOrigin,
};
