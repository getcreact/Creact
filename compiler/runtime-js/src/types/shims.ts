import type {CrCursorState, CrNativeTextSelection, CrNodeLayoutBox, CrNodeRect} from "../native-api/types.js";

export interface CrEngineDriver {
  createPrimitive(type: string, propsJSON: string): number;

  destroyPrimitive(handle: number): void;

  setProps(handle: number, propsJSON: string): void;

  appendChild(parent: number, child: number): void;

  removeChild(parent: number, child: number): void;

  insertBefore(parent: number, child: number, before: number): void;

  setRoot(handle: number): void;

  setVars(varsJSON: string, replace?: boolean): void;
}

export interface CrNativeShim {
  dispatch(json: string): void;

  query(name: string, json: string, resolve: (json: string) => void, reject: (message: string) => void): void;

  subscribe(listener: (json: string) => void): number;

  unsubscribe(token: number): void;

  scrollBy(handle: number, deltaY: number, deltaX?: number): void;

  scrollTo(handle: number, y: number | undefined, x?: number): void;

  getScrollX(handle: number): number;

  getScrollY(handle: number): number;

  getContentWidth(handle: number): number;

  getContentHeight(handle: number): number;

  getViewportWidth(handle: number): number;

  getViewportHeight(handle: number): number;

  setFocus(handle: number): void;

  getNodeRect(handle: number): CrNodeRect | null;

  getNodeLayoutBox?(handle: number): CrNodeLayoutBox | null;

  getWindowState?(): {focused: boolean; hidden: boolean} | null;

  getNodeClientRects?(handle: number): CrNodeRect[] | null;

  getCursorState(): CrCursorState;

  getTextValue?(handle: number): string | null;

  getTextSelection?(handle: number): CrNativeTextSelection | null;

  setTextSelection?(handle: number, start: number, end: number, backward?: boolean): void;

  setLayoutListener?(listener: (() => void) | null): void;

  requestLayoutNotify?(): void;

  smoothScrollTo?(handle: number, y: number | undefined, x?: number): void;

  setPointerCapture?(handle: number, pointerId: number): boolean | undefined;

  releasePointerCapture?(handle: number, pointerId: number): boolean | undefined;
}

export type CrInputListener = (handle: number, eventJSON: string) => boolean | number | undefined;

export interface CrInputShim {
  subscribe(listener: CrInputListener): number;

  unsubscribe(token: number): void;

  setQuietEvents?(types: string): void;
}
