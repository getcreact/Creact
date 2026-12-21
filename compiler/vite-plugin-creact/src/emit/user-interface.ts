import {asObject} from "../values/lcss.js";
import {dropUnrecognized} from "./support.js";
import type {CrPropertyEmitterTable} from "./types.js";
import type {CrEmitContext} from "../types.js";

function emitCursor(context: CrEmitContext, property: string, value: unknown): void {
  const cursor = typeof value === "string" ? value : asObject(value)?.keyword;
  if (typeof cursor !== "string") {
    dropUnrecognized(context, property);

    return;
  }

  context.out.cursor = cursor;
}

function appearanceKeyword(value: unknown): string {
  if (typeof value === "string") return value;

  const node = asObject(value);
  if (typeof node?.value === "string") return node.value;

  return typeof node?.type === "string" ? node.type : "none";
}

function emitAppearance(context: CrEmitContext, _property: string, value: unknown): void {
  context.out.appearance = appearanceKeyword(value);
}

export const USER_INTERFACE_EMITTERS: CrPropertyEmitterTable = {
  cursor: emitCursor,
  appearance: emitAppearance,
};
