import {cascadeCompare} from "../../reconciler/prop-order.js";
import type {PrimitiveTypeName} from "../../reconciler/wire/opcodes.js";
import type {CrLayoutMode} from "../modules.js";
import type {CrDeclarations} from "../types.js";
import applyAssetProps from "./assets.js";
import {ATTRIBUTE_NAMES, AXIS_EXPANSIONS, NON_STYLE_PROPS, UNIFORM_EXPANSIONS} from "./property-tables.js";
import {camelToKebab, cssPropertyName, formatValue, isSingleToken} from "./values.js";

export interface CrTranslatedProps {
  css: Record<string, string>;
  attrs: Record<string, string>;
  text: string | null;
  value: string | null;
  caretPos: number | null;
  focused: boolean | null;
}

const GRADIENT_PATTERN = /gradient\s*\(/i;
const STARTING_STYLE_PREFIX = "starting:";

function attributeValue(raw: unknown): string | null {
  if (typeof raw !== "boolean") return String(raw);

  return raw ? "" : null;
}

function splitProps(props: Record<string, unknown>, attrs: CrDeclarations): string[] {
  const styleKeys: string[] = [];
  for (const key in props) {
    const raw = props[key];
    if (raw === null || raw === undefined) continue;

    const attrName = ATTRIBUTE_NAMES[key];
    if (attrName) {
      const value = attributeValue(raw);
      if (value !== null) attrs[attrName] = value;
    } else if (!NON_STYLE_PROPS.has(key) && !key.startsWith(STARTING_STYLE_PREFIX)) {
      styleKeys.push(key);
    }
  }

  return styleKeys.sort(cascadeCompare);
}

function writeBackground(css: CrDeclarations, value: string): void {
  if (GRADIENT_PATTERN.test(value) || /^url\(/i.test(value)) css["background-image"] = value;
  else css["background-color"] = value;
}

function writeAll(css: CrDeclarations, targets: readonly string[], value: string): void {
  for (const target of targets) css[target] = value;
}

function writeUniform(css: CrDeclarations, key: string, targets: readonly string[], value: string): void {
  if (!isSingleToken(value)) {
    css[camelToKebab(key)] = value;

    return;
  }

  writeAll(css, targets, value);
}

function writeTextOverflow(css: CrDeclarations, value: string, props: Record<string, unknown>): void {
  css["text-overflow"] = value;
  if (value !== "ellipsis" || props.overflow !== undefined) return;

  if (props.overflowX === undefined) css["overflow-x"] = "hidden";
  if (props.overflowY === undefined) css["overflow-y"] = "hidden";
}

function nativeFlexFactor(raw: unknown): number | null {
  const factor = typeof raw === "string" && raw.trim() !== "" ? Number(raw) : raw;

  return typeof factor === "number" && Number.isFinite(factor) && factor >= 0 ? factor : null;
}

function writeNativeFlex(css: CrDeclarations, raw: unknown, value: string): void {
  const factor = nativeFlexFactor(raw);
  if (factor === null) css.flex = value;
  else css.flex = factor > 0 ? `${factor} 0 0px` : "0 0 auto";
}

function writeStyleProp(css: CrDeclarations, key: string, props: Record<string, unknown>, layoutMode: CrLayoutMode): void {
  const value = formatValue(key, props[key]);
  if (value === null) return;

  const uniform = UNIFORM_EXPANSIONS[key];
  const axis = AXIS_EXPANSIONS[key];
  if (key === "flex" && layoutMode === "native") writeNativeFlex(css, props[key], value);
  else if (key === "background" || key === "backgroundImage") writeBackground(css, value);
  else if (uniform) writeUniform(css, key, uniform, value);
  else if (axis) writeAll(css, axis, value);
  else if (key === "textOverflow") writeTextOverflow(css, value, props);
  else css[cssPropertyName(key)] = value;
}

function textOf(raw: unknown): string | null {
  if (typeof raw === "string") return raw;

  if (typeof raw === "number") return String(raw);

  return null;
}

function collapseText(props: Record<string, unknown>): string | null {
  return textOf(props.text) ?? textOf(props.textValue);
}

export function translateProps(type: PrimitiveTypeName, props: Record<string, unknown>, assetsBase: string, layoutMode: CrLayoutMode = "browser"): CrTranslatedProps {
  const css: CrDeclarations = {};
  const attrs: CrDeclarations = {};

  for (const key of splitProps(props, attrs)) writeStyleProp(css, key, props, layoutMode);
  applyAssetProps(type, props, assetsBase, css, attrs);

  if (type === "textinput" && typeof props.placeholder === "string") {
    attrs.placeholder = props.placeholder;
  }

  if (type === "textinput" && props.secure === true) attrs.type = "password";

  return {
    css,
    attrs,
    text: type === "text" ? collapseText(props) : null,
    value: type === "textinput" ? (textOf(props.value) ?? collapseText(props)) : null,
    caretPos: typeof props.caretPos === "number" ? props.caretPos : null,
    focused: typeof props.focused === "boolean" ? props.focused : null,
  };
}
