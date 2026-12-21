import type {CrElement} from "./element.js";
import {CrDOMRect, domRect, nodeRect, scrollOffset} from "./geometry.js";
import {handleOf} from "./handle.js";
import {defineMembers} from "./member-definition.js";
import {native} from "./native.js";
import {type CrScrollIntoViewOptions, type CrScrollToOptions, scrollHandleTo, scrollIntoViewOptions, scrollNodeIntoView, scrollToOptions} from "./scroll.js";

const scrollMembers: ThisType<CrElement> = {
  getBoundingClientRect(): CrDOMRect {
    return nodeRect(handleOf(this)) ?? new CrDOMRect();
  },

  getClientRects(): CrDOMRect[] {
    const rects = native()?.getNodeClientRects?.(handleOf(this));
    if (rects) return rects.map(domRect);

    const rect = nodeRect(handleOf(this));

    return rect ? [rect] : [];
  },

  get offsetParent(): CrElement | null {
    return this.hidden ? null : this.parentElement;
  },

  get scrollTop(): number {
    return scrollOffset(handleOf(this), "y");
  },

  set scrollTop(value: number) {
    scrollHandleTo(handleOf(this), undefined, Number(value), false);
  },

  get scrollLeft(): number {
    return scrollOffset(handleOf(this), "x");
  },

  set scrollLeft(value: number) {
    scrollHandleTo(handleOf(this), Number(value), undefined, false);
  },

  scrollTo(optionsOrX?: CrScrollToOptions | number, y?: number): void {
    const options = scrollToOptions(optionsOrX, y);
    scrollHandleTo(handleOf(this), options.left, options.top, options.behavior === "smooth");
  },

  scrollBy(optionsOrX?: CrScrollToOptions | number, y?: number): void {
    const options = scrollToOptions(optionsOrX, y);
    const left = options.left === undefined ? undefined : this.scrollLeft + Number(options.left);
    const top = options.top === undefined ? undefined : this.scrollTop + Number(options.top);
    scrollHandleTo(handleOf(this), left, top, options.behavior === "smooth");
  },

  scrollIntoView(arg?: boolean | CrScrollIntoViewOptions): void {
    const options = scrollIntoViewOptions(arg);
    scrollNodeIntoView(this.__crNode, options.block ?? "start", options.inline ?? "nearest", options.behavior === "smooth");
  },

  scrollIntoViewIfNeeded(center = true): void {
    const mode = center ? "center" : "nearest";
    scrollNodeIntoView(this.__crNode, mode, mode, false, true);
  },
};

export default function installScrollMembers(prototype: object): void {
  defineMembers(prototype, scrollMembers);
}
