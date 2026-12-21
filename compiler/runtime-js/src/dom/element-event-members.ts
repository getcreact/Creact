import {currentFocusHandle} from "../reconciler/pseudo-state.js";
import type {CrElement} from "./element.js";
import {elementLayer} from "./element-layer.js";
import {handleOf} from "./handle.js";
import {dispatchElementEvent} from "./listener-dispatch.js";
import {addElementListener, removeElementListener} from "./listener-registry.js";
import {defineMembers} from "./member-definition.js";
import {native} from "./native.js";
import {hasCapture, releaseCapture, setCapture} from "./pointer-capture.js";
import {scrollNodeIntoView} from "./scroll.js";
import {isRoot} from "./tree.js";
import type {CrDispatchedEvent, CrDomListener, CrDomListenerOptions, CrFocusOptions} from "./types.js";

const eventMembers: ThisType<CrElement> = {
  focus(options?: CrFocusOptions): void {
    native()?.setFocus(handleOf(this));
    if (!options?.preventScroll) scrollNodeIntoView(this.__crNode, "nearest", "nearest", false);
  },

  blur(): void {
    if (currentFocusHandle() === handleOf(this)) native()?.setFocus(0);
  },

  setPointerCapture(pointerId: number): void {
    setCapture(handleOf(this), Number(pointerId));
  },

  releasePointerCapture(pointerId: number): void {
    releaseCapture(handleOf(this), Number(pointerId));
  },

  hasPointerCapture(pointerId: number): boolean {
    return hasCapture(handleOf(this), Number(pointerId));
  },

  addEventListener(type: string, listener: CrDomListener | null, options?: CrDomListenerOptions): void {
    if (listener) addElementListener(this.__crNode, String(type), listener, options);
  },

  removeEventListener(type: string, listener: CrDomListener | null, options?: CrDomListenerOptions): void {
    if (listener) removeElementListener(this.__crNode, String(type), listener, options);
  },

  dispatchEvent(event: CrDispatchedEvent): boolean {
    return dispatchElementEvent(this.__crNode, event);
  },

  click(): void {
    const allowed = this.dispatchEvent({type: "click", bubbles: true});
    const node = this.__crNode;
    if (!isRoot(node)) elementLayer.defaultActions?.(node, "click", !allowed);
  },
};

export default function installEventMembers(prototype: object): void {
  defineMembers(prototype, eventMembers);
}
