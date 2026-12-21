import {clampUnit, lcssColorToHex} from "../values/color.js";
import {asObject} from "../values/lcss.js";
import {coerceNumber} from "../values/units.js";
import {RECT_SIDES} from "./box-model.js";
import {kebabToCamel} from "./prop-tables.js";
import {dropUnrecognized} from "./support.js";
import type {CrPropertyEmitterTable} from "./types.js";
import type {CrEmitContext} from "../types.js";

export function setHexColor(context: CrEmitContext, key: string, color: unknown, dropDetail: string = key): void {
  const hex = lcssColorToHex(color);
  if (hex == null) {
    context.drop("unsupported-color", dropDetail);

    return;
  }

  context.out[key] = hex;
}

export function emitColorProperty(context: CrEmitContext, property: string, value: unknown): void {
  setHexColor(context, kebabToCamel(property), value, property);
}

function emitBorderSideColors(context: CrEmitContext, sides: Readonly<Record<string, unknown>>): void {
  const colors = RECT_SIDES.map((side) => sides[side.toLowerCase()]);
  const hexes = colors.map(lcssColorToHex);
  if (hexes[0] != null && hexes.every((hex) => hex === hexes[0])) {
    context.out.borderColor = hexes[0];

    return;
  }

  RECT_SIDES.forEach((side, index) => {
    setHexColor(context, `border${side}Color`, colors[index]);
  });
}

function emitBorderColor(context: CrEmitContext, property: string, value: unknown): void {
  const sides = asObject(value);
  if (sides != null && RECT_SIDES.some((side) => side.toLowerCase() in sides)) {
    emitBorderSideColors(context, sides);

    return;
  }

  emitColorProperty(context, property, value);
}

function emitOpacity(context: CrEmitContext, property: string, value: unknown): void {
  const opacity = coerceNumber(value);
  if (opacity == null) {
    dropUnrecognized(context, property);

    return;
  }

  context.out.opacity = clampUnit(opacity);
}

export const COLOR_EMITTERS: CrPropertyEmitterTable = {
  "border-color": emitBorderColor,
  opacity: emitOpacity,
};
