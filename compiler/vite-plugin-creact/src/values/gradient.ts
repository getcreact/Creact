import {asArray, asObject, typeTag} from "./lcss.js";
import {effectNum, percentText} from "./number-format.js";
import {lcssAngleToDeg} from "./units.js";
import {positionText} from "./position.js";
import {calcFailure, colorFailure, degText, effectColorToHex, lengthPercentText, percentageOf, serializeAll, serialized, unsupported} from "./serialized.js";
import type {CrUnitConverter} from "../types.js";
import type {CrNode, CrPositionOptions, CrSerialized} from "./types.js";

const MAX_GRADIENT_STOPS = 32;

const DEFAULT_RADIAL_EXTENT = "farthest-corner";

const GRADIENT_POSITION: CrPositionOptions = {keywordsAsPercent: false};

type CrGradientFamily = "linear" | "radial" | "conic";

interface CrGradientKind {
  functionName: string;
  family: CrGradientFamily;
}

const GRADIENT_KINDS: Readonly<Record<string, CrGradientKind>> = {
  linear: {functionName: "linear-gradient", family: "linear"},
  "repeating-linear": {functionName: "repeating-linear-gradient", family: "linear"},
  radial: {functionName: "radial-gradient", family: "radial"},
  "repeating-radial": {functionName: "repeating-radial-gradient", family: "radial"},
  conic: {functionName: "conic-gradient", family: "conic"},
  "repeating-conic": {functionName: "repeating-conic-gradient", family: "conic"},
};

function stopPosition(position: CrNode, conic: boolean, conv: CrUnitConverter): string | null {
  const percent = percentageOf(position);
  if (percent != null) return percentText(percent);

  if (position.type !== "dimension") return null;

  return conic ? degText(position.value) : lengthPercentText(position, conv);
}

function stopPositionFailure(position: CrNode, conic: boolean): string {
  if (position.type === "calc") return "calc() color stop positions are not supported";

  return conic ? "conic color stop positions must be angles or percentages" : "color stop positions must be lengths or percentages";
}

function stopText(item: unknown, conic: boolean, conv: CrUnitConverter): CrSerialized {
  const stop = asObject(item);
  if (stop?.type === "hint") {
    return unsupported("color interpolation hints (a bare position between two stops) are not supported");
  }

  if (stop?.type !== "color-stop") return unsupported("unsupported color stop syntax");

  const hex = effectColorToHex(stop.color);
  if (hex == null) return unsupported(`color stop: ${colorFailure(stop.color)}`);

  const position = asObject(stop.position);
  if (position == null) return serialized(hex);

  const text = stopPosition(position, conic, conv);

  return text == null ? unsupported(stopPositionFailure(position, conic)) : serialized(`${hex} ${text}`);
}

function gradientStops(items: readonly unknown[], conic: boolean, conv: CrUnitConverter): CrSerialized {
  const stops = serializeAll(items, ", ", (item) => stopText(item, conic, conv));
  if (!stops.ok) return stops;

  if (items.length < 2) return unsupported("a gradient needs at least two color stops");

  if (items.length > MAX_GRADIENT_STOPS) {
    return unsupported(`more than ${MAX_GRADIENT_STOPS} color stops`);
  }

  return stops;
}

function linearDirection(value: unknown): string | null {
  const direction = asObject(value);
  switch (direction?.type) {
    case "angle":
      return degText(direction.value);
    case "horizontal":
    case "vertical":
      return typeof direction.value === "string" ? `to ${direction.value}` : null;
    case "corner":
      return typeof direction.vertical === "string" && typeof direction.horizontal === "string" ? `to ${direction.vertical} ${direction.horizontal}` : null;
    default:
      return null;
  }
}

function radialAxes(size: CrNode | null): readonly unknown[] | null {
  if (size?.type === "radius") return [size.value];

  if (size?.type === "size") return [size.x, size.y];

  return null;
}

function radialSize(shape: CrNode, conv: CrUnitConverter): CrSerialized {
  const size = asObject(shape.value);
  if (size?.type === "extent" && typeof size.value === "string") {
    return serialized(size.value === DEFAULT_RADIAL_EXTENT ? "" : size.value);
  }

  const axes = radialAxes(size);
  if (axes == null) return unsupported("unsupported radial gradient size");

  const texts = axes.map((axis) => lengthPercentText(axis, conv));
  const failed = texts.indexOf(null);

  return failed < 0 ? serialized(texts.join(" ")) : unsupported(`radial size: ${calcFailure(axes[failed])}`);
}

function linearGradientText(gradient: CrNode, stops: string): CrSerialized {
  const direction = linearDirection(gradient.direction);

  return direction == null ? unsupported("unsupported linear gradient direction") : serialized(`(${direction}, ${stops})`);
}

function radialGradientText(gradient: CrNode, stops: string, conv: CrUnitConverter): CrSerialized {
  const shapeNode = asObject(gradient.shape);
  const shape = shapeNode?.type === "circle" ? "circle" : "ellipse";
  const size = shapeNode == null ? serialized("") : radialSize(shapeNode, conv);
  if (!size.ok) return size;

  const at = positionText(gradient.position, conv, GRADIENT_POSITION);
  if (!at.ok) return at;

  const head = size.text === "" ? shape : `${shape} ${size.text}`;

  return serialized(`(${head} at ${at.text}, ${stops})`);
}

function conicStartDeg(angle: unknown): number | null {
  return angle == null ? 0 : lcssAngleToDeg(angle);
}

function conicGradientText(gradient: CrNode, stops: string, conv: CrUnitConverter): CrSerialized {
  const from = conicStartDeg(gradient.angle);
  if (from == null) return unsupported("unsupported conic gradient angle");

  const at = positionText(gradient.position, conv, GRADIENT_POSITION);

  return at.ok ? serialized(`(from ${effectNum(from)}deg at ${at.text}, ${stops})`) : at;
}

function gradientBody(gradient: CrNode, family: CrGradientFamily, stops: string, conv: CrUnitConverter): CrSerialized {
  switch (family) {
    case "linear":
      return linearGradientText(gradient, stops);
    case "radial":
      return radialGradientText(gradient, stops, conv);
    case "conic":
      return conicGradientText(gradient, stops, conv);
  }
}

export function serializeGradient(layer: unknown, conv: CrUnitConverter): CrSerialized {
  const image = asObject(layer);
  const imageType = typeTag(image);
  if (imageType === "url") return unsupported("url() images are not supported");

  if (imageType !== "gradient") {
    return unsupported(`${imageType || "this kind of"} images are not supported`);
  }

  const gradient = asObject(image?.value);
  const type = typeof gradient?.type === "string" ? gradient.type : "";
  const kind = GRADIENT_KINDS[type];
  if (gradient == null || kind == null) {
    return unsupported(`${type || "unknown"} gradients are not supported`);
  }

  if ((asArray(gradient.vendorPrefix)?.length ?? 0) > 0) {
    return unsupported("vendor-prefixed gradients are not supported (use the unprefixed form)");
  }

  const stops = gradientStops(asArray(gradient.items) ?? [], kind.family === "conic", conv);
  if (!stops.ok) return stops;

  const body = gradientBody(gradient, kind.family, stops.text, conv);

  return body.ok ? serialized(`${kind.functionName}${body.text}`) : body;
}

export function serializeBackgroundImage(value: unknown, conv: CrUnitConverter): CrSerialized {
  const layers = asArray(value);
  if (layers == null || layers.length === 0) return unsupported("unrecognized value");

  if (layers.length > 1) return unsupported("multiple background layers are not supported");

  return serializeGradient(layers[0], conv);
}
