import type {CrNodeLayoutBox, CrNodeRect} from "../native-api/types.js";
import type {CrNativeShim} from "../types/shims.js";
import {native} from "./native.js";

export class CrDOMRect {
  constructor(
    public x = 0,
    public y = 0,
    public width = 0,
    public height = 0,
  ) {}

  get left(): number {
    return Math.min(this.x, this.x + this.width);
  }

  get top(): number {
    return Math.min(this.y, this.y + this.height);
  }

  get right(): number {
    return Math.max(this.x, this.x + this.width);
  }

  get bottom(): number {
    return Math.max(this.y, this.y + this.height);
  }

  toJSON(): {
    x: number;
    y: number;
    width: number;
    height: number;
    top: number;
    right: number;
    bottom: number;
    left: number;
  } {
    const {x, y, width, height, top, right, bottom, left} = this;

    return {x, y, width, height, top, right, bottom, left};
  }

  static fromRect(rect?: {x?: number; y?: number; width?: number; height?: number}): CrDOMRect {
    return new CrDOMRect(rect?.x ?? 0, rect?.y ?? 0, rect?.width ?? 0, rect?.height ?? 0);
  }
}

export function intersectRects(a: CrDOMRect, b: CrDOMRect): CrDOMRect | null {
  const left = Math.max(a.left, b.left);
  const top = Math.max(a.top, b.top);
  const right = Math.min(a.right, b.right);
  const bottom = Math.min(a.bottom, b.bottom);
  if (right < left || bottom < top) return null;

  return new CrDOMRect(left, top, right - left, bottom - top);
}

export function domRect(r: CrNodeRect): CrDOMRect {
  return new CrDOMRect(r.x, r.y, r.w, r.h);
}

export function nodeRect(handle: number): CrDOMRect | null {
  const r = native()?.getNodeRect(handle);

  return r ? domRect(r) : null;
}

export function layoutBoxOf(handle: number): CrNodeLayoutBox | null {
  const n = native();
  if (n?.getNodeLayoutBox) return n.getNodeLayoutBox(handle);

  const r = n?.getNodeRect(handle);

  return r ? {...r, bt: 0, br: 0, bb: 0, bl: 0, pt: 0, pr: 0, pb: 0, pl: 0} : null;
}

export type CrAxis = "x" | "y";

const AXES = {
  x: {scroll: "getScrollX", content: "getContentWidth", viewport: "getViewportWidth"},
  y: {scroll: "getScrollY", content: "getContentHeight", viewport: "getViewportHeight"},
} as const;

export function scrollOffset(handle: number, axis: CrAxis): number {
  return native()?.[AXES[axis].scroll](handle) ?? 0;
}

export function maxScroll(n: CrNativeShim, handle: number, axis: CrAxis): number {
  return n[AXES[axis].content](handle) - n[AXES[axis].viewport](handle);
}

export function clientSize(handle: number, axis: CrAxis): number {
  const box = layoutBoxOf(handle);
  const borders = !box ? 0 : axis === "x" ? box.bl + box.br : box.bt + box.bb;

  return Math.max(0, Math.round((native()?.[AXES[axis].viewport](handle) ?? 0) - borders));
}

export function scrollSize(handle: number, axis: CrAxis): number {
  const n = native();
  if (!n) return 0;

  return Math.round(Math.max(n[AXES[axis].content](handle), n[AXES[axis].viewport](handle)));
}

export function offsetWithin(handle: number, parent: number | null, axis: CrAxis): number {
  const own = layoutBoxOf(handle);
  if (parent === null || !own) return 0;

  const pr = layoutBoxOf(parent);
  if (!pr) return Math.round(own[axis]);

  const border = axis === "x" ? pr.bl : pr.bt;
  const scrolled = native()?.getNodeLayoutBox ? 0 : scrollOffset(parent, axis);

  return Math.round(own[axis] - pr[axis] - border + scrolled);
}

export function clamp(value: number, max: number): number {
  if (!Number.isFinite(value)) return 0;

  return Math.min(Math.max(value, 0), Math.max(max, 0));
}
