import type {CrNodeLayoutBox} from "../../src/native-api/types.js";
import {nodeForHandle} from "../../src/reconciler/node-registry.js";

type Rect = {x: number; y: number; w: number; h: number};

export class FakeNative {
  rects = new Map<number, Rect>();
  content = new Map<number, {w: number; h: number}>();
  scroll = new Map<number, {x: number; y: number}>();
  focused: number[] = [];
  smooth: unknown[][] = [];
  text = new Map<number, {value: string; start: number; end: number; backward: boolean}>();
  layoutListener: (() => void) | null = null;
  notifyRequests = 0;
  captures: unknown[][] = [];

  private ancestorScroll(handle: number): {x: number; y: number} {
    let x = 0;
    let y = 0;
    for (let p = nodeForHandle(handle)?.parent; p && "kind" in p; p = p.parent) {
      const s = this.scroll.get(p.hostHandle);
      x += s?.x ?? 0;
      y += s?.y ?? 0;
    }

    return {x, y};
  }

  getNodeRect = (h: number): Rect | null => {
    const r = this.rects.get(h);
    if (!r) return null;

    const s = this.ancestorScroll(h);

    return {x: r.x - s.x, y: r.y - s.y, w: r.w, h: r.h};
  };
  getNodeLayoutBox?: (h: number) => CrNodeLayoutBox | null;
  getViewportWidth = (h: number): number => this.rects.get(h)?.w ?? 0;
  getViewportHeight = (h: number): number => this.rects.get(h)?.h ?? 0;
  getContentWidth = (h: number): number => this.content.get(h)?.w ?? this.rects.get(h)?.w ?? 0;
  getContentHeight = (h: number): number => this.content.get(h)?.h ?? this.rects.get(h)?.h ?? 0;
  getScrollX = (h: number): number => this.scroll.get(h)?.x ?? 0;
  getScrollY = (h: number): number => this.scroll.get(h)?.y ?? 0;
  scrollCalls: {h: number; y?: number; x?: number}[] = [];
  scrollTo = (h: number, y?: number, x?: number): void => {
    this.scrollCalls.push({h, y, x});
    const s = this.scroll.get(h) ?? {x: 0, y: 0};
    const maxX = Math.max(0, this.getContentWidth(h) - this.getViewportWidth(h));
    const maxY = Math.max(0, this.getContentHeight(h) - this.getViewportHeight(h));
    this.scroll.set(h, {x: Math.min(x ?? s.x, maxX), y: Math.min(y ?? s.y, maxY)});
  };
  scrollBy = (h: number, dy: number, dx = 0): void => {
    const s = this.scroll.get(h) ?? {x: 0, y: 0};
    this.scroll.set(h, {x: s.x + dx, y: s.y + dy});
  };
  setFocus = (h: number): void => {
    this.focused.push(h);
  };
  getCursorState = () => ({visible: false, x: 0, y: 0, hovered: false});
  getTextValue = (h: number): string | null => this.text.get(h)?.value ?? null;
  getTextSelection = (h: number) => {
    const t = this.text.get(h);

    return t ? {start: t.start, end: t.end, backward: t.backward} : null;
  };
  setTextSelection = (h: number, start: number, end: number, backward = false): void => {
    const t = this.text.get(h);
    if (t) this.text.set(h, {...t, start, end, backward});
  };
  setLayoutListener = (fn: (() => void) | null): void => {
    this.layoutListener = fn;
  };
  requestLayoutNotify = (): void => {
    this.notifyRequests++;
  };
  setPointerCapture = (...args: unknown[]): void => {
    this.captures.push(["set", ...args]);
  };
  releasePointerCapture = (...args: unknown[]): void => {
    this.captures.push(["release", ...args]);
  };
}
