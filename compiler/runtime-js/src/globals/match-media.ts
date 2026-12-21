import {subscribeStyleChanges} from "../reconciler/style/invalidation.js";
import type {CrViewportTest} from "../reconciler/style/media-query.js";
import {type CrPlatformValues, platformValuesOf} from "../reconciler/style/platform-values.js";
import {getViewport} from "../reconciler/style/viewport.js";
import {StyleChange} from "../reconciler/style/types.js";
import {watchSignal} from "./abort-algorithm.js";
import {CrEvent} from "./event.js";
import defineEventHandler from "./event-handler.js";
import {CrEventTarget, hasListeners} from "./event-target.js";
import type {CrEventCallback, CrEventInit, CrListenerOptions} from "./types.js";
import parseMediaList from "./media-list.js";
import {executing, requireArgs} from "./webidl/args.js";
import {internalSlot} from "./webidl/brand.js";
import {defineReadonly, defineTag, installMissing} from "./webidl/define.js";

function currentValues(): CrPlatformValues {
  return platformValuesOf(getViewport());
}

interface CrMediaQueryListEventInit extends CrEventInit {
  media?: string;
  matches?: boolean;
}

export class CrMediaQueryListEvent extends CrEvent {
  declare readonly media: string;
  declare readonly matches: boolean;

  constructor(type: string, init?: CrMediaQueryListEventInit) {
    super(type, init);
    defineReadonly(this, {media: String(init?.media ?? ""), matches: Boolean(init?.matches)});
  }
}

defineTag(CrMediaQueryListEvent.prototype, "MediaQueryListEvent");

interface CrMediaQueryState {
  readonly media: string;
  readonly test: CrViewportTest;
  last: boolean;
}

const queryStates = new WeakMap<object, CrMediaQueryState>();

function queryStateOf(list: unknown): CrMediaQueryState {
  return internalSlot(queryStates, list, "a MediaQueryList");
}

const watched = new Set<CrMediaQueryList>();

let unsubscribe: (() => void) | null = null;

function reportChanges(): void {
  const values = currentValues();
  for (const list of Array.from(watched)) {
    const state = queryStateOf(list);
    const matches = state.test(values);
    if (matches === state.last) continue;

    state.last = matches;
    list.dispatchEvent(new CrMediaQueryListEvent("change", {media: state.media, matches}));
  }
}

function startWatching(list: CrMediaQueryList): void {
  if (!watched.has(list)) {
    const state = queryStateOf(list);
    state.last = state.test(currentValues());
    watched.add(list);
  }

  unsubscribe ??= subscribeStyleChanges((change) => {
    if (change === StyleChange.Viewport) reportChanges();
  });
}

function stopWatching(list: CrMediaQueryList): void {
  watched.delete(list);
  if (watched.size > 0 || !unsubscribe) return;

  unsubscribe();
  unsubscribe = null;
}

function updateWatch(list: CrMediaQueryList): void {
  if (hasListeners(list, "change")) startWatching(list);
  else stopWatching(list);
}

const CONSTRUCT = Symbol("CrMediaQueryList.construct");

export class CrMediaQueryList extends CrEventTarget {
  declare onchange: ((event: CrMediaQueryListEvent) => unknown) | null;

  constructor(token?: unknown, query = "") {
    if (token !== CONSTRUCT) throw new TypeError("Illegal constructor");

    super();
    const {media, test} = parseMediaList(query);
    queryStates.set(this, {media, test, last: false});
  }

  get media(): string {
    return queryStateOf(this).media;
  }

  get matches(): boolean {
    return queryStateOf(this).test(currentValues());
  }

  addListener(callback: CrEventCallback | null): void {
    this.addEventListener("change", callback);
  }

  removeListener(callback: CrEventCallback | null): void {
    this.removeEventListener("change", callback);
  }

  override addEventListener(type: string, callback: CrEventCallback | null | undefined, options?: boolean | CrListenerOptions): void {
    super.addEventListener(type, callback, options);
    if (String(type) !== "change") return;

    const signal = typeof options === "object" && options !== null ? options.signal : null;
    if (signal) watchSignal(signal, () => updateWatch(this));
    updateWatch(this);
  }

  override removeEventListener(type: string, callback: CrEventCallback | null | undefined, options?: boolean | CrListenerOptions): void {
    super.removeEventListener(type, callback, options);
    if (String(type) === "change") updateWatch(this);
  }

  override dispatchEvent(event: CrEvent): boolean {
    const result = super.dispatchEvent(event);
    if (event.type === "change") updateWatch(this);

    return result;
  }
}

defineTag(CrMediaQueryList.prototype, "MediaQueryList");
defineEventHandler(CrMediaQueryList.prototype, "change");

export function crMatchMedia(...args: [query: string]): CrMediaQueryList {
  requireArgs(executing("matchMedia", "Window"), args.length);

  return new CrMediaQueryList(CONSTRUCT, String(args[0]));
}

export function watchedMediaQueryLists(): number {
  return watched.size;
}

export function installMatchMedia(globals: object): void {
  installMissing(globals, {
    matchMedia: crMatchMedia,
    MediaQueryList: CrMediaQueryList,
    MediaQueryListEvent: CrMediaQueryListEvent,
  });
}
