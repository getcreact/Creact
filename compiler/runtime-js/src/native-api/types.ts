import type {CrElement} from "../dom/element.js";
import type {CrNodeHandle} from "../reconciler/types.js";

export type CrNodeRef = CrElement | CrNodeHandle;

export type CrOptionalNodeRef = CrNodeRef | null | undefined;

export type CrScrollDelta = number | {readonly x?: number; readonly y?: number};

export interface CrNodeRect {
  x: number;
  y: number;
  w: number;
  h: number;
}

export interface CrNodeLayoutBox extends CrNodeRect {
  bt: number;
  br: number;
  bb: number;
  bl: number;
  pt: number;
  pr: number;
  pb: number;
  pl: number;
}

export interface CrNativeTextSelection {
  readonly start: number;
  readonly end: number;
  readonly backward: boolean;
}

export interface CrCursorState {
  visible: boolean;
  x: number;
  y: number;
  hovered: boolean;
}
