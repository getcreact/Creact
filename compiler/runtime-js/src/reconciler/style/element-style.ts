import {isEventProp} from "../event-handlers.js";
import {SHORTHAND_LONGHANDS} from "../prop-order.js";
import type {CrClassStyle} from "./class-cascade.js";
import {type CrClassName, classKeyOf} from "./class-list.js";
import {resolveElementStyle} from "./class-names.js";
import {isCustomPropertyName} from "./custom-property.js";
import {checkElementProps} from "./diagnostics.js";
import {TAG_PROP} from "./element-tag.js";
import {resolveInlineStyleValues} from "./inline-style.js";
import expandShorthand from "./shorthand-expansion.js";
import {isSplitShorthand} from "./shorthand-split.js";
import {elementVarNames} from "./style-tables.js";
import type {CrStyleNode, CrStyleObject, CrVariantFlags, CrVariantState} from "./types.js";
import coerceCssValue from "./value-coercion.js";
import {collectDefinitions, elementScope, forgetElementScope} from "./var-scope.js";
import {classesUseElementVars, readsDefinedVar} from "./var-usage.js";
import {type CrVarValues, containsVarCall, substituteVars} from "./vars.js";

declare const process: {env: {NODE_ENV?: string}};

const UNSENT_PROPS: ReadonlySet<string> = new Set(["className", "style", "children", "key", "ref", "checked", "selected", TAG_PROP]);

let scopedLayers = new WeakMap<CrStyleObject, WeakMap<CrVarValues, CrStyleObject>>();

export function clearScopedLayers(): void {
  scopedLayers = new WeakMap();
}

function isHostPassthroughProp(key: string): boolean {
  return !UNSENT_PROPS.has(key) && !isEventProp(key);
}

function inlineStyleOf(style: unknown): CrStyleObject | null {
  return style && typeof style === "object" ? (style as CrStyleObject) : null;
}

function inlineUsesElementVars(inline: CrStyleObject): boolean {
  const defined = elementVarNames().defined;
  const hasDefined = defined.size > 0;
  for (const key in inline) {
    if (isCustomPropertyName(key) || (hasDefined && readsDefinedVar(inline[key], defined))) return true;
  }

  return false;
}

export function readsVarScope(props: Record<string, unknown>): boolean {
  if (classesUseElementVars(classKeyOf(props.className))) return true;

  const inline = inlineStyleOf(props.style);

  return inline !== null && inlineUsesElementVars(inline);
}

function elementVars(classStyle: CrClassStyle | null, inline: CrStyleObject | null, node: CrStyleNode | null): CrVarValues | null {
  const inlineVars = inline !== null && inlineUsesElementVars(inline);
  if (!classStyle?.usesElementVars && !inlineVars) {
    if (node) forgetElementScope(node);

    return null;
  }

  const layers = [classStyle?.normal, inlineVars ? inline : null, classStyle?.important];

  return elementScope(node, collectDefinitions(layers));
}

function resolveWithScope(style: CrStyleObject, scope: CrVarValues): CrStyleObject {
  const out: CrStyleObject = {};
  const shorthands: [string, string][] = [];
  for (const key in style) {
    const value = style[key];
    if (isCustomPropertyName(key)) continue;

    if (typeof value !== "string" || !containsVarCall(value)) {
      out[key] = value;
      continue;
    }

    const text = substituteVars(value, scope);
    if (text === null) continue;

    if (isSplitShorthand(key)) shorthands.push([key, text]);
    else setCoerced(out, key, text);
  }

  for (const [key, text] of shorthands) Object.assign(out, expandShorthand(style, key, text));

  return out;
}

function setCoerced(out: CrStyleObject, key: string, text: string): void {
  const coerced = coerceCssValue(key, text);
  if (coerced !== undefined) out[key] = coerced;
}

function scopedLayer(style: CrStyleObject, scope: CrVarValues): CrStyleObject {
  let byScope = scopedLayers.get(style);
  if (!byScope) {
    byScope = new WeakMap();
    scopedLayers.set(style, byScope);
  }

  let layer = byScope.get(scope);
  if (!layer) {
    layer = resolveWithScope(style, scope);
    byScope.set(scope, layer);
  }

  return layer;
}

function classLayer(style: CrStyleObject | null | undefined, classStyle: CrClassStyle | null, scope: CrVarValues | null): CrStyleObject | null {
  if (!style) return null;

  return scope && classStyle?.usesElementVars ? scopedLayer(style, scope) : style;
}

function inlineLayer(inline: CrStyleObject, scope: CrVarValues | null): CrStyleObject {
  if (!scope) return resolveInlineStyleValues(inline);

  const substituted: CrStyleObject = {};
  for (const key in inline) {
    const value = inline[key];
    const text = typeof value === "string" && containsVarCall(value) && !isCustomPropertyName(key) ? substituteVars(value, scope) : value;
    if (text !== null) substituted[key] = text;
  }

  return resolveInlineStyleValues(substituted);
}

function clearLonghands(out: CrStyleObject, key: string): void {
  const longhands = SHORTHAND_LONGHANDS[key];
  if (!longhands) return;

  for (let i = 0; i < longhands.length; i++) delete out[longhands[i]];
}

function layerOver(out: CrStyleObject, layer: CrStyleObject, declared = layer): void {
  for (const key in declared) if (declared[key] != null) clearLonghands(out, key);
  for (const key in layer) {
    const value = layer[key];
    if (value === null) delete out[key];
    else out[key] = value;
  }
}

export function resolveStyle(className: CrClassName | undefined, state?: CrVariantState | CrVariantFlags): CrStyleObject {
  return className ? buildPropsForHost({className}, state) : {};
}

export function buildPropsForHost(props: Record<string, unknown>, state?: CrVariantState | CrVariantFlags, node: CrStyleNode | null = null, type?: string): Record<string, unknown> {
  if (process.env.NODE_ENV !== "production") checkElementProps(type ?? "box", props);
  const classStyle = resolveElementStyle(props, state, node, type);
  const inline = inlineStyleOf(props.style);
  const scope = elementVars(classStyle, inline, node);
  const out: Record<string, unknown> = {...classLayer(classStyle.normal, classStyle, scope)};
  if (inline) layerOver(out, inlineLayer(inline, scope), inline);

  for (const key in props) {
    if (isHostPassthroughProp(key)) out[key] = props[key];
  }

  const declaredImportant = classStyle.important;
  const important = classLayer(declaredImportant, classStyle, scope);
  if (important && declaredImportant) layerOver(out, important, declaredImportant);

  return out;
}
