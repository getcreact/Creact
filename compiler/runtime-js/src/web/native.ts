import type {CrCursorState, CrNodeRect} from "../native-api/types.js";
import type {CrNativeShim} from "../types/shims.js";
import type {WebEngine} from "./engine/engine.js";
import {stageRectOf, stageRectsOf} from "./geometry.js";
import type {WebInput} from "./input/input.js";
import {TokenSubscribers} from "./subscribers.js";
import type {CrDomElement} from "./types.js";

type CrEventCallback = (json: string) => void;

type CrQueryAnswer = (name: string, payload: string) => Promise<unknown> | unknown;

interface CrWebNativeOptions {
  readonly engine: WebEngine;
  readonly input: WebInput;
  readonly getScale: () => number;
  readonly onDispatch?: (json: string) => void;
  readonly onQuery?: CrQueryAnswer;
}

export class WebNative implements CrNativeShim {
  private readonly engine: WebEngine;

  private readonly input: WebInput;

  private readonly getScale: () => number;

  private readonly onDispatch: ((json: string) => void) | null;

  private readonly onQuery: CrQueryAnswer | null;

  private readonly subscribers = new TokenSubscribers<CrEventCallback>("bridge event handler");

  constructor(options: CrWebNativeOptions) {
    this.engine = options.engine;
    this.input = options.input;
    this.getScale = options.getScale;
    this.onDispatch = options.onDispatch ?? null;
    this.onQuery = options.onQuery ?? null;
  }

  dispatch(json: string): void {
    this.onDispatch?.(json);
  }

  query(name: string, json: string, resolve: (json: string) => void, reject: (message: string) => void): void {
    const answer = this.onQuery;
    if (!answer) {
      resolve("{}");

      return;
    }

    new Promise((settle) => settle(answer(name, json))).then(
      (value) => resolve(JSON.stringify(value ?? {})),
      (error) => reject(String(error)),
    );
  }

  subscribe(callback: CrEventCallback): number {
    return this.subscribers.subscribe(callback);
  }

  unsubscribe(token: number): void {
    this.subscribers.unsubscribe(token);
  }

  pushEvent(event: unknown): void {
    const json = typeof event === "string" ? event : JSON.stringify(event);
    this.subscribers.notify((callback) => callback(json));
  }

  scrollBy(handle: number, deltaY: number, deltaX = 0): void {
    const element = this.elementOf(handle);
    if (!element) return;

    element.scrollTop += deltaY;
    element.scrollLeft += deltaX;
  }

  scrollTo(handle: number, y: number | undefined, x?: number): void {
    const element = this.elementOf(handle);
    if (!element) return;

    if (y !== undefined) element.scrollTop = y;
    if (x !== undefined) element.scrollLeft = x;
  }

  getScrollX(handle: number): number {
    return this.elementOf(handle)?.scrollLeft ?? 0;
  }

  getScrollY(handle: number): number {
    return this.elementOf(handle)?.scrollTop ?? 0;
  }

  getContentWidth(handle: number): number {
    return this.elementOf(handle)?.scrollWidth ?? 0;
  }

  getContentHeight(handle: number): number {
    return this.elementOf(handle)?.scrollHeight ?? 0;
  }

  getViewportWidth(handle: number): number {
    return this.elementOf(handle)?.clientWidth ?? 0;
  }

  getViewportHeight(handle: number): number {
    return this.elementOf(handle)?.clientHeight ?? 0;
  }

  setFocus(handle: number): void {
    this.input.focusHandle(handle);
  }

  getNodeRect(handle: number): CrNodeRect | null {
    const element = this.elementOf(handle);

    return element ? stageRectOf(this.engine.stage, element, this.scale()) : null;
  }

  getNodeClientRects(handle: number): CrNodeRect[] | null {
    const element = this.elementOf(handle);

    return element ? stageRectsOf(this.engine.stage, element, this.scale()) : null;
  }

  getCursorState(): CrCursorState {
    return this.input.cursorState();
  }

  private elementOf(handle: number): CrDomElement | null {
    return this.engine.node(handle)?.element ?? null;
  }

  private scale(): number {
    return this.getScale() || 1;
  }
}
