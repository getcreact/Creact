import {CORNER_FIELDS} from "./border.js";
import {positionText} from "../values/position.js";
import {lengthPercentText, serializeAll, serialized, unsupported} from "../values/serialized.js";
import {asArray, asObject} from "../values/lcss.js";
import type {CrEmitContext, CrUnitConverter} from "../types.js";
import type {CrNode, CrPositionOptions, CrSerialized} from "../values/types.js";

export const CLIP_PATH_SHAPES_REASON = "only inset(), circle(), ellipse() and polygon() are supported";

const CLIP_LENGTH_REASON = "calc() and unsupported lengths are not supported";

const CLIP_PATH_NONE = "none";

const CLIP_POSITION: CrPositionOptions = {keywordsAsPercent: true};

const DEFAULT_REFERENCE_BOX = "border-box";

const INSET_SIDES = 4;

type CrCorner = readonly unknown[];

function clipLengthTexts(values: readonly unknown[], converter: CrUnitConverter): string[] | null {
  const texts: string[] = [];
  for (const value of values) {
    const text = lengthPercentText(value, converter);
    if (text == null) return null;

    texts.push(text);
  }

  return texts;
}

function clipLengths(values: readonly unknown[], converter: CrUnitConverter): CrSerialized {
  const texts = clipLengthTexts(values, converter);

  return texts == null ? unsupported(CLIP_LENGTH_REASON) : serialized(texts.join(" "));
}

function insetCorners(shape: CrNode): CrCorner[] {
  const radius = asObject(shape.radius);

  return CORNER_FIELDS.map((field) => asArray(radius?.[field]) ?? []);
}

function isEllipticalCorner(corner: CrCorner, converter: CrUnitConverter): boolean {
  if (corner.length < 2) return false;

  return lengthPercentText(corner[0], converter) !== lengthPercentText(corner[1], converter);
}

function hasRoundedCorner(radii: readonly string[]): boolean {
  return radii.some((radius) => parseFloat(radius) !== 0);
}

function insetText(shape: CrNode, context: CrEmitContext): CrSerialized {
  const sides = asArray(shape.rect) ?? [];
  if (sides.length !== INSET_SIDES) return unsupported(CLIP_PATH_SHAPES_REASON);

  const rect = clipLengths(sides, context.conv);
  if (!rect.ok) return rect;

  const corners = insetCorners(shape);
  if (corners.some((corner) => isEllipticalCorner(corner, context.conv))) {
    context.warn("clip-path: elliptical inset() corners are approximated with the horizontal radius");
  }

  const radii = clipLengthTexts(
    corners.map((corner) => corner[0]),
    context.conv,
  );
  if (radii == null) return unsupported(CLIP_LENGTH_REASON);

  const round = hasRoundedCorner(radii) ? ` round ${radii.join(" ")}` : "";

  return serialized(`inset(${rect.text}${round})`);
}

function shapeRadius(radius: unknown, converter: CrUnitConverter): CrSerialized {
  const node = asObject(radius);
  if (node?.type === "closest-side" || node?.type === "farthest-side") return serialized(node.type);

  return clipLengths([node?.value], converter);
}

function radialShapeText(name: string, radii: readonly unknown[], shape: CrNode, converter: CrUnitConverter): CrSerialized {
  const radiusText = serializeAll(radii, " ", (radius) => shapeRadius(radius, converter));
  if (!radiusText.ok) return radiusText;

  const center = positionText(shape.position, converter, CLIP_POSITION);

  return center.ok ? serialized(`${name}(${radiusText.text} at ${center.text})`) : center;
}

function polygonPoint(value: unknown, converter: CrUnitConverter): CrSerialized {
  const point = asObject(value);

  return clipLengths([point?.x, point?.y], converter);
}

function polygonText(shape: CrNode, converter: CrUnitConverter): CrSerialized {
  const points = asArray(shape.points) ?? [];
  if (points.length === 0) return unsupported("polygon() needs points");

  const list = serializeAll(points, ", ", (point) => polygonPoint(point, converter));
  const rule = shape.fillRule === "evenodd" ? "evenodd, " : "";

  return list.ok ? serialized(`polygon(${rule}${list.text})`) : list;
}

function clipShapeText(value: CrNode, context: CrEmitContext): CrSerialized {
  const shape = asObject(value.shape);
  const body = asObject(shape?.value);
  if (shape == null || body == null) return unsupported(CLIP_PATH_SHAPES_REASON);

  switch (shape.type) {
    case "inset":
      return insetText(body, context);
    case "circle":
      return radialShapeText("circle", [body.radius], body, context.conv);
    case "ellipse":
      return radialShapeText("ellipse", [body.radiusX, body.radiusY], body, context.conv);
    case "polygon":
      return polygonText(body, context.conv);
    default:
      return unsupported(CLIP_PATH_SHAPES_REASON);
  }
}

export function emitClipPath(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  if (node?.type === "none") {
    context.out.clipPath = CLIP_PATH_NONE;

    return;
  }

  const result = node?.type === "shape" ? clipShapeText(node, context) : unsupported(CLIP_PATH_SHAPES_REASON);
  if (!result.ok) {
    context.drop("unsupported-value", `${property}: ${result.reason}`);

    return;
  }

  const box = typeof node?.referenceBox === "string" ? node.referenceBox : DEFAULT_REFERENCE_BOX;
  if (box !== DEFAULT_REFERENCE_BOX) {
    context.warn(`${property}: the ${box} reference box is approximated as border-box`);
  }

  context.out.clipPath = result.text;
}
