import type {CrParent} from "../reconciler/instance-types.js";
import {maxScroll} from "./geometry.js";
import {native} from "./native.js";
import {type CrDomNode, isRoot} from "./tree.js";

type CrScrollBehavior = "auto" | "instant" | "smooth";

export interface CrScrollToOptions {
  top?: number;
  left?: number;
  behavior?: CrScrollBehavior;
}

export type CrScrollLogicalPosition = "start" | "center" | "end" | "nearest";

export interface CrScrollIntoViewOptions {
  block?: CrScrollLogicalPosition;
  inline?: CrScrollLogicalPosition;
  behavior?: CrScrollBehavior;
}

export function scrollToOptions(optionsOrX?: CrScrollToOptions | number, y?: number): CrScrollToOptions {
  return typeof optionsOrX === "object" && optionsOrX !== null ? optionsOrX : {left: optionsOrX, top: y};
}

export function scrollIntoViewOptions(arg?: boolean | CrScrollIntoViewOptions): CrScrollIntoViewOptions {
  if (arg === false) return {block: "end", inline: "nearest"};

  return typeof arg === "object" && arg !== null ? arg : {};
}

function scrollTarget(value: number): number {
  return Number.isFinite(value) ? Math.max(value, 0) : 0;
}

export function scrollHandleTo(handle: number, x: number | undefined, y: number | undefined, smooth: boolean): void {
  const n = native();
  if (!n || !handle) return;

  const nx = x === undefined ? undefined : scrollTarget(x);
  const ny = y === undefined ? undefined : scrollTarget(y);
  if (nx === undefined && ny === undefined) return;

  if (smooth && typeof n.smoothScrollTo === "function") n.smoothScrollTo(handle, ny, nx);
  else n.scrollTo(handle, ny, nx);
}

function isWithin(pos: number, size: number, cpos: number, csize: number): boolean {
  return pos >= cpos && pos + size <= cpos + csize;
}

function alignDelta(pos: number, size: number, cpos: number, csize: number, mode: CrScrollLogicalPosition): number {
  switch (mode) {
    case "start":
      return pos - cpos;
    case "end":
      return pos + size - (cpos + csize);
    case "center":
      return pos + size / 2 - (cpos + csize / 2);
    default:
      if (isWithin(pos, size, cpos, csize)) return 0;

      if ((pos < cpos && size <= csize) || (pos + size > cpos + csize && size > csize)) return pos - cpos;

      return pos + size - (cpos + csize);
  }
}

export function scrollNodeIntoView(node: CrDomNode, block: CrScrollLogicalPosition, inline: CrScrollLogicalPosition, smooth: boolean, onlyIfNeeded = false): void {
  const n = native();
  if (!n || isRoot(node)) return;

  for (let p: CrParent | null = node.parent; p && !isRoot(p); p = p.parent) {
    const ph = p.hostHandle;
    const maxY = maxScroll(n, ph, "y");
    const maxX = maxScroll(n, ph, "x");
    if (maxY <= 0 && maxX <= 0) continue;

    const el = n.getNodeRect(node.hostHandle);
    const c = n.getNodeRect(ph);
    if (!el || !c) return;

    const cw = n.getViewportWidth(ph) || c.w;
    const ch = n.getViewportHeight(ph) || c.h;
    const skipY = maxY <= 0 || (onlyIfNeeded && isWithin(el.y, el.h, c.y, ch));
    const skipX = maxX <= 0 || (onlyIfNeeded && isWithin(el.x, el.w, c.x, cw));
    const dy = skipY ? 0 : alignDelta(el.y, el.h, c.y, ch, block);
    const dx = skipX ? 0 : alignDelta(el.x, el.w, c.x, cw, inline);
    if (dy === 0 && dx === 0) continue;

    scrollHandleTo(ph, dx === 0 ? undefined : n.getScrollX(ph) + dx, dy === 0 ? undefined : n.getScrollY(ph) + dy, smooth);
  }
}
