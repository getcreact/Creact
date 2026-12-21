import {lcssColorToHex} from "../values/color.js";
import {serializeGradient} from "../values/gradient.js";
import {asArray, asObject, typeTag} from "../values/lcss.js";
import {setHexColor} from "./color.js";
import type {CrPropertyEmitterTable} from "./types.js";
import type {CrEmitContext} from "../types.js";

const TRANSPARENT_HEX = "#00000000";

function emitBackgroundImage(context: CrEmitContext, property: string, image: unknown): void {
  const gradient = serializeGradient(image, context.conv);
  if (!gradient.ok) {
    context.drop("gradient", `${property}: ${gradient.reason}`);

    return;
  }

  context.out.backgroundImage = gradient.text;
}

function emitBackground(context: CrEmitContext, property: string, value: unknown): void {
  const layers = asArray(value);
  if (layers == null || layers.length !== 1) {
    context.drop("gradient", `${property}: multiple background layers are not supported`);

    return;
  }

  const layer = asObject(layers[0]);
  if (typeTag(layer?.image) === "none") {
    setHexColor(context, "backgroundColor", layer?.color, "background");

    return;
  }

  emitBackgroundImage(context, property, layer?.image);
  if (lcssColorToHex(layer?.color) !== TRANSPARENT_HEX) {
    setHexColor(context, "backgroundColor", layer?.color, "background");
  }
}

export const BACKGROUND_EMITTERS: CrPropertyEmitterTable = {
  background: emitBackground,
};
