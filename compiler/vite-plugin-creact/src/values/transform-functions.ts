import {asArray, asObject, typeTag} from "./lcss.js";
import {effectNum} from "./number-format.js";
import {transformLengthText} from "./length-quantity.js";
import {matrix3dText, matrixNodeText} from "./transform-matrix.js";
import {lcssAngleToDeg, lcssEffectLengthPx} from "./units.js";
import type {CrUnitConverter} from "../types.js";

const IDENTITY = "";

function scalarValue(value: unknown): number | null {
  if (typeof value === "number") return value;

  const node = asObject(value);
  if (node == null) return null;

  return typeof node.value === "number" ? node.value : scalarValue(node.value);
}

function scalarText(value: unknown): string | null {
  const scalar = scalarValue(value);

  return scalar == null ? null : effectNum(scalar);
}

function degreesText(deg: number): string {
  return `${effectNum(deg)}deg`;
}

function isZeroLength(value: unknown, conv: CrUnitConverter): boolean {
  return value == null || value === 0 || lcssEffectLengthPx(value, conv) === 0;
}

function pairArguments(value: unknown): [unknown, unknown] | null {
  const args = asArray(value);
  if (args != null) return args.length === 2 ? [args[0], args[1]] : null;

  const node = asObject(value);

  return node != null && "x" in node ? [node.x, node.y] : null;
}

function translatePairText(x: unknown, y: unknown, conv: CrUnitConverter): string | null {
  const xText = transformLengthText(x, conv);
  const yText = transformLengthText(y, conv);

  return xText == null || yText == null ? null : `translate(${xText}, ${yText})`;
}

function translateText(value: unknown, conv: CrUnitConverter): string | null {
  const pair = pairArguments(value);

  return pair == null ? null : translatePairText(pair[0], pair[1], conv);
}

function translate3dText(value: unknown, conv: CrUnitConverter): string | null {
  const args = asArray(value);
  if (args?.length !== 3 || !isZeroLength(args[2], conv)) return null;

  return translatePairText(args[0], args[1], conv);
}

function scaleText(value: unknown): string | null {
  const pair = pairArguments(value);
  const x = scalarText(pair ? pair[0] : value);
  if (x == null) return null;

  const y = pair ? scalarText(pair[1]) : x;

  return y == null ? null : `scale(${x}, ${y})`;
}

function scale3dText(value: unknown): string | null {
  const args = asArray(value);
  if (args?.length !== 3 || scalarValue(args[2]) !== 1) return null;

  return scaleText([args[0], args[1]]);
}

function rotateText(value: unknown): string | null {
  const deg = lcssAngleToDeg(value);

  return deg == null ? null : `rotate(${degreesText(deg)})`;
}

export function zAxisRotationDeg(x: unknown, y: unknown, z: unknown, deg: number): number | null {
  if (deg === 0 || (x === 0 && y === 0 && z === 0)) return 0;

  if (x !== 0 || y !== 0 || typeof z !== "number" || z === 0) return null;

  return z > 0 ? deg : -deg;
}

function rotate3dText(value: unknown): string | null {
  const args = asArray(value);
  const deg = lcssAngleToDeg(args?.[3]);
  if (args?.length !== 4 || deg == null) return null;

  const [x, y, z] = args;
  const zDeg = zAxisRotationDeg(x, y, z, deg);
  if (zDeg === null) return null;

  return zDeg === 0 ? IDENTITY : `rotate(${degreesText(zDeg)})`;
}

function zeroAngleIdentity(value: unknown): string | null {
  return lcssAngleToDeg(value) === 0 ? IDENTITY : null;
}

function skewText(value: unknown): string | null {
  const args = asArray(value) ?? [value];
  const xDeg = lcssAngleToDeg(args[0]);
  const yDeg = args.length > 1 ? lcssAngleToDeg(args[1]) : 0;
  if (xDeg == null || yDeg == null || args.length > 2) return null;

  return xDeg === 0 && yDeg === 0 ? IDENTITY : `skew(${degreesText(xDeg)}, ${degreesText(yDeg)})`;
}

function skewAxisText(type: "skewX" | "skewY", value: unknown): string | null {
  const deg = lcssAngleToDeg(value);
  if (deg == null) return null;

  return deg === 0 ? IDENTITY : `${type}(${degreesText(deg)})`;
}

function stringifyTransformFunction(transformFunction: unknown, conv: CrUnitConverter): string | null {
  const node = asObject(transformFunction);
  if (node == null) return null;

  const type = typeTag(node);
  const value = node.value;

  switch (type) {
    case "translate":
      return translateText(value, conv);
    case "translateX":
    case "translateY": {
      const length = transformLengthText(value, conv);

      return length == null ? null : `${type}(${length})`;
    }
    case "translateZ":
      return isZeroLength(value, conv) ? IDENTITY : null;
    case "translate3d":
      return translate3dText(value, conv);
    case "scale":
      return scaleText(value);
    case "scaleX":
    case "scaleY": {
      const factor = scalarText(value);

      return factor == null ? null : `${type}(${factor})`;
    }
    case "scaleZ":
      return scalarValue(value) === 1 ? IDENTITY : null;
    case "scale3d":
      return scale3dText(value);
    case "rotate":
    case "rotateZ":
      return rotateText(value);
    case "rotateX":
    case "rotateY":
      return zeroAngleIdentity(value);
    case "rotate3d":
      return rotate3dText(value);
    case "skew":
      return skewText(value);
    case "skewX":
    case "skewY":
      return skewAxisText(type, value);
    case "matrix":
      return matrixNodeText(value);
    case "matrix3d":
      return matrix3dText(value);
    case "perspective":
      return typeTag(value) === "none" ? IDENTITY : null;
    default:
      return null;
  }
}

const IDENTITY_TRANSFORM = "none";

export function stringifyTransformList(value: unknown, conv: CrUnitConverter): string | null {
  const functions = asArray(value);
  if (functions == null || functions.length === 0) return null;

  const parts: string[] = [];
  for (const transformFunction of functions) {
    const text = stringifyTransformFunction(transformFunction, conv);
    if (text == null) return null;

    if (text !== IDENTITY) parts.push(text);
  }

  return parts.length === 0 ? IDENTITY_TRANSFORM : parts.join(" ");
}
