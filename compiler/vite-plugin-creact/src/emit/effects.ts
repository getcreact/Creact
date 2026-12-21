import {kebabToCamel} from "./prop-tables.js";
import {PROPERTY_DROP_CATEGORY} from "./drop-tables.js";
import {MAX_SHADOWS} from "./style-limits.js";
import {CLIP_PATH_SHAPES_REASON} from "./clip-path.js";
import {serializeBackgroundImage} from "../values/gradient.js";
import {colorFailure, degText, effectColorToHex, pxText, serializeAll, serialized, unsupported} from "../values/serialized.js";
import {asArray, asObject, typeTag} from "../values/lcss.js";
import {effectNum} from "../values/number-format.js";
import {stringifyTransformList} from "../values/transform-functions.js";
import type {CrEmitContext, CrUnitConverter} from "../types.js";
import type {CrNode, CrSerialized} from "../values/types.js";

export const EFFECT_NONE = "none";

type CrEffectSerializer = (value: unknown, converter: CrUnitConverter) => CrSerialized;

interface CrShadowShape {
  readonly spread: boolean;
  readonly inset: boolean;
}

const MISSING_SHADOW_LENGTH = "0px";

function shadowLengths(shadow: CrNode, converter: CrUnitConverter, withSpread: boolean): string[] | null {
  const lengths = [shadow.xOffset, shadow.yOffset, shadow.blur];
  if (withSpread) lengths.push(shadow.spread);

  const texts: string[] = [];
  for (const length of lengths) {
    const text = length == null ? MISSING_SHADOW_LENGTH : pxText(length, converter);
    if (text == null) return null;

    texts.push(text);
  }

  return texts;
}

function serializeShadow(value: unknown, converter: CrUnitConverter, shape: CrShadowShape): CrSerialized {
  const shadow = asObject(value);
  if (shadow == null) return unsupported("unrecognized shadow");

  if (shadow.inset === true && !shape.inset) return unsupported("inset is not allowed here");

  const hex = effectColorToHex(shadow.color);
  if (hex == null) return unsupported(`shadow color: ${colorFailure(shadow.color)}`);

  const lengths = shadowLengths(shadow, converter, shape.spread);
  if (lengths == null) return unsupported("unsupported shadow length");

  const text = `${lengths.join(" ")} ${hex}`;

  return serialized(shadow.inset === true ? `inset ${text}` : text);
}

function shadowListSerializer(shape: CrShadowShape): CrEffectSerializer {
  return (value, converter) => {
    const layers = asArray(value);
    if (layers == null || layers.length === 0) return unsupported("unrecognized value");

    if (layers.length > MAX_SHADOWS) {
      return unsupported(`more than ${MAX_SHADOWS} shadows (the native limit)`);
    }

    return serializeAll(layers, ", ", (layer) => serializeShadow(layer, converter, shape));
  };
}

type CrFilterFunction = (argument: unknown, converter: CrUnitConverter) => CrSerialized;

const DROP_SHADOW: CrShadowShape = {spread: false, inset: false};

function blurText(argument: unknown, converter: CrUnitConverter): CrSerialized {
  const radius = pxText(argument, converter);

  return radius == null ? unsupported("blur(): unsupported length") : serialized(`blur(${radius})`);
}

function hueRotateText(argument: unknown): CrSerialized {
  const angle = degText(argument);

  return angle == null ? unsupported("hue-rotate(): unsupported angle") : serialized(`hue-rotate(${angle})`);
}

function dropShadowText(argument: unknown, converter: CrUnitConverter): CrSerialized {
  const shadow = serializeShadow(argument, converter, DROP_SHADOW);

  return shadow.ok ? serialized(`drop-shadow(${shadow.text})`) : shadow;
}

function amountFilter(name: string): CrFilterFunction {
  return (argument) => {
    const amount = asObject(argument);
    if (typeof amount?.value !== "number") return unsupported(`${name}(): unsupported amount`);

    return serialized(`${name}(${effectNum(amount.value)})`);
  };
}

const FILTER_FUNCTIONS: Readonly<Record<string, CrFilterFunction>> = {
  blur: blurText,
  "hue-rotate": hueRotateText,
  "drop-shadow": dropShadowText,
  brightness: amountFilter("brightness"),
  contrast: amountFilter("contrast"),
  grayscale: amountFilter("grayscale"),
  invert: amountFilter("invert"),
  opacity: amountFilter("opacity"),
  saturate: amountFilter("saturate"),
  sepia: amountFilter("sepia"),
};

const UNNAMED_FILTER = "this";

function filterFunction(type: string, argument: unknown, converter: CrUnitConverter): CrSerialized {
  if (type === "url") return unsupported("url() filters are not supported");

  const serialize = FILTER_FUNCTIONS[type];
  if (serialize == null) {
    return unsupported(`${type || UNNAMED_FILTER}() filters are not supported`);
  }

  return serialize(argument, converter);
}

function serializeFilter(value: unknown, converter: CrUnitConverter): CrSerialized {
  const filter = asObject(value);
  const list = filter?.type === "filters" ? asArray(filter.value) : null;
  if (list == null || list.length === 0) return unsupported("unrecognized value");

  return serializeAll(list, " ", (entry) => filterFunction(typeTag(entry), asObject(entry)?.value, converter));
}

function serializeTransform(value: unknown, converter: CrUnitConverter): CrSerialized {
  const text = stringifyTransformList(value, converter);

  return text == null ? unsupported("unsupported transform function") : serialized(text);
}

const EFFECT_SERIALIZERS: Readonly<Record<string, CrEffectSerializer>> = {
  "background-image": serializeBackgroundImage,
  "box-shadow": shadowListSerializer({spread: true, inset: true}),
  "text-shadow": shadowListSerializer({spread: false, inset: false}),
  transform: serializeTransform,
  filter: serializeFilter,
  "backdrop-filter": serializeFilter,
};

function isNoneValue(value: unknown): boolean {
  const list = asArray(value);
  if (list != null) return list.length === 0 || (list.length === 1 && typeTag(list[0]) === "none");

  return typeTag(value) === "none";
}

export function emitEffect(context: CrEmitContext, property: string, value: unknown): void {
  const key = kebabToCamel(property);
  if (isNoneValue(value)) {
    context.out[key] = EFFECT_NONE;

    return;
  }

  const serialize = EFFECT_SERIALIZERS[property];
  const result = serialize ? serialize(value, context.conv) : unsupported("unsupported value");
  if (!result.ok) {
    const category = PROPERTY_DROP_CATEGORY[property] ?? "unsupported-value";
    context.drop(category, `${property}: ${result.reason}`);

    return;
  }

  context.out[key] = result.text;
}

export function unparsedPaintReason(property: string, text: string): string | null {
  const isBackground = property === "background" || property === "background-image";
  if (isBackground && /gradient\([^)]*\bin\s+[a-z-]+/i.test(text)) {
    return "gradient color interpolation (`in <colorspace>`) is not supported";
  }

  if (property === "clip-path" && /\b(path|rect|xywh|shape)\(/i.test(text)) {
    return CLIP_PATH_SHAPES_REASON;
  }

  if (property === "text-shadow" && /\binset\b/i.test(text)) {
    return "inset is not valid for text-shadow";
  }

  return null;
}
