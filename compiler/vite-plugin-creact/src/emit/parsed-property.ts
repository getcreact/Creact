import {BACKGROUND_EMITTERS} from "./background.js";
import {BORDER_EMITTERS} from "./border.js";
import {BOX_LAYOUT_EMITTERS} from "./box-layout.js";
import {BOX_MODEL_EMITTERS} from "./box-model.js";
import {COLOR_EMITTERS} from "./color.js";
import {DECORATION_EMITTERS} from "./decoration.js";
import {emitClipPath} from "./clip-path.js";
import {emitFallbackProperty} from "./support.js";
import type {CrPropertyEmitterTable} from "./types.js";
import {FLEX_LAYOUT_EMITTERS} from "./flex-layout.js";
import {INDIVIDUAL_TRANSFORM_EMITTERS} from "./individual-transforms.js";
import {TEXT_EMITTERS} from "./text.js";
import {TIMING_EMITTERS} from "./timing.js";
import {USER_INTERFACE_EMITTERS} from "./user-interface.js";
import {VALUE_TYPE_EMITTERS} from "./value-types.js";
import type {CrEmitContext} from "../types.js";

export const PROPERTY_EMITTER_GROUPS: Readonly<Record<string, CrPropertyEmitterTable>> = {
  "value-types": VALUE_TYPE_EMITTERS,
  "box-model": BOX_MODEL_EMITTERS,
  border: BORDER_EMITTERS,
  background: BACKGROUND_EMITTERS,
  color: COLOR_EMITTERS,
  "flex-layout": FLEX_LAYOUT_EMITTERS,
  "box-layout": BOX_LAYOUT_EMITTERS,
  text: TEXT_EMITTERS,
  "user-interface": USER_INTERFACE_EMITTERS,
  timing: TIMING_EMITTERS,
  decoration: DECORATION_EMITTERS,
  "individual-transforms": INDIVIDUAL_TRANSFORM_EMITTERS,
  "clip-path": {"clip-path": emitClipPath},
};

export const PARSED_PROPERTY_EMITTERS: CrPropertyEmitterTable = Object.assign({}, ...Object.values(PROPERTY_EMITTER_GROUPS));

export function emitParsedProperty(context: CrEmitContext, property: string, value: unknown): void {
  const emitter = PARSED_PROPERTY_EMITTERS[property] ?? emitFallbackProperty;
  emitter(context, property, value);
}
