import {handleOf} from "../dom/handle.js";
import {native} from "../dom/native.js";
import type {CrCursorState, CrNodeRect, CrOptionalNodeRef} from "./types.js";

const HIDDEN_CURSOR: CrCursorState = {visible: false, x: 0, y: 0, hovered: false};

export function getNodeRect(node: CrOptionalNodeRef): CrNodeRect | null {
  if (!node) return null;

  return native()?.getNodeRect(handleOf(node)) ?? null;
}

export function getCursorState(): CrCursorState {
  return native()?.getCursorState() ?? {...HIDDEN_CURSOR};
}
