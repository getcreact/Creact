import {kebabToCamel} from "./prop-tables.js";
import {emitColorProperty} from "./color.js";
import {setNumericOrString} from "./support.js";
import type {CrPropertyEmitter, CrPropertyEmitterTable} from "./types.js";
import type {CrEmitContext} from "../types.js";
import {coerceFontSize, coerceLayoutLength, coerceLength} from "../values/length-coercion.js";

const LENGTH_PROPERTIES = [
  "width",
  "height",
  "min-width",
  "min-height",
  "max-width",
  "max-height",
  "top",
  "right",
  "bottom",
  "left",
  "padding-top",
  "padding-right",
  "padding-bottom",
  "padding-left",
  "margin-top",
  "margin-right",
  "margin-bottom",
  "margin-left",
  "flex-basis",
];

const COLOR_PROPERTIES = ["background-color", "color", "border-top-color", "border-right-color", "border-bottom-color", "border-left-color", "outline-color", "text-decoration-color"];

const GRID_PROPERTIES = [
  "grid",
  "grid-template",
  "grid-template-columns",
  "grid-template-rows",
  "grid-template-areas",
  "grid-auto-columns",
  "grid-auto-rows",
  "grid-auto-flow",
  "grid-column",
  "grid-column-start",
  "grid-column-end",
  "grid-row",
  "grid-row-start",
  "grid-row-end",
  "grid-area",
];

function emitLengthProperty(context: CrEmitContext, property: string, value: unknown): void {
  setNumericOrString(context, kebabToCamel(property), coerceLayoutLength(value, context.conv));
}

function emitLetterSpacing(context: CrEmitContext, _property: string, value: unknown): void {
  setNumericOrString(context, "letterSpacing", coerceLength(value, context.conv));
}

function emitFontSize(context: CrEmitContext, _property: string, value: unknown): void {
  setNumericOrString(context, "fontSize", coerceFontSize(value, context.conv));
}

function warnGridIgnored(context: CrEmitContext, property: string): void {
  context.warn(`${property} ignored because creact uses flex (no CSS Grid). Use display:flex + flexBasis on children for column layouts.`);
}

export function warnGridStack(context: CrEmitContext, keyword: string): void {
  context.warn(`display: ${keyword} is laid out as a single-column stack (no grid tracks, placement or spans; justify-items/justify-self align items across it)`);
}

function emittersFor(emitter: CrPropertyEmitter, properties: readonly string[]): CrPropertyEmitterTable {
  return Object.fromEntries(properties.map((property) => [property, emitter]));
}

export const VALUE_TYPE_EMITTERS: CrPropertyEmitterTable = {
  ...emittersFor(emitLengthProperty, LENGTH_PROPERTIES),
  "letter-spacing": emitLetterSpacing,
  "font-size": emitFontSize,
  ...emittersFor(emitColorProperty, COLOR_PROPERTIES),
  ...emittersFor(warnGridIgnored, GRID_PROPERTIES),
};
