import type {CrEngineDriver} from "../types/shims.js";
import {CrBoundedCache} from "./bounded-cache.js";
import {cascadeCompare, cascadeStringify, isCascadeSorted} from "./prop-order.js";
import type {CrPrimitiveType} from "./types.js";
import {CommandRing} from "./wire/command-ring.js";
import {exposesRing, readRingSurface, ringMismatch} from "./wire/ring-support.js";

const PROPS_SENT_THROUGH_RING = "";

const CASCADE_ORDER_CACHE_LIMIT = 512;

const KEY_LIST_SEPARATOR = "\u0001";

interface CrTransport {
  engine: CrEngineDriver;
  jsonForced: boolean;
  ring: CommandRing | null;
}

let transport: CrTransport | null = null;

const cascadeOrderCache = new CrBoundedCache<string[]>(CASCADE_ORDER_CACHE_LIMIT);

export function engine(): CrEngineDriver {
  const driver = globalThis.__cr_engine;
  if (!driver) {
    throw new Error("creact: globalThis.__cr_engine is missing. The host engine must register the primitive driver before evaluating the bundle.");
  }

  return driver;
}

export function engineOrNull(): CrEngineDriver | null {
  return globalThis.__cr_engine ?? null;
}

function isJsonForced(): boolean {
  return globalThis.__cr_force_json === true;
}

function whyRingIsUnusable(driver: CrEngineDriver): string | null {
  const surface = readRingSurface(driver);
  if (surface) return ringMismatch(surface);

  return exposesRing(driver) ? "the engine's ring is not an ArrayBuffer" : null;
}

function ringFor(driver: CrEngineDriver): CommandRing | null {
  if (!exposesRing(driver)) return null;

  const reason = whyRingIsUnusable(driver);
  if (reason === null) return new CommandRing(driver, cascadeStringify);

  console.warn(`creact: using the slower JSON protocol because ${reason}`);

  return null;
}

function activeRing(): CommandRing | null {
  const driver = globalThis.__cr_engine;
  if (!driver) return null;

  const jsonForced = isJsonForced();
  if (transport?.engine !== driver || transport.jsonForced !== jsonForced) {
    transport = {engine: driver, jsonForced, ring: jsonForced ? null : ringFor(driver)};
  }

  return transport.ring;
}

export function activeRingStats(): CommandRing["stats"] | null {
  return activeRing()?.stats ?? null;
}

export function flushCommands(): void {
  transport?.ring?.flush();
}

function cascadeOrderedKeys(props: Record<string, unknown>): string[] {
  const keys = Object.keys(props);
  if (keys.length < 2 || isCascadeSorted(keys)) return keys;

  const signature = keys.join(KEY_LIST_SEPARATOR);

  return cascadeOrderCache.get(signature) ?? cascadeOrderCache.remember(signature, keys.sort(cascadeCompare));
}

export function opSetProps(handle: number, props: Record<string, unknown>): void {
  const ring = activeRing();
  if (!ring) {
    engineOrNull()?.setProps(handle, cascadeStringify(props));

    return;
  }

  ring.setProps(handle, props, cascadeOrderedKeys(props));
}

export function opCreate(type: CrPrimitiveType, props: Record<string, unknown>): number {
  const ring = activeRing();
  if (!ring) return engine().createPrimitive(type, cascadeStringify(props));

  const handle = engine().createPrimitive(type, PROPS_SENT_THROUGH_RING);
  ring.announceCreated(handle, type);
  opSetProps(handle, props);

  return handle;
}

export function opDestroy(handle: number): void {
  const ring = activeRing();
  if (ring) ring.destroy(handle);
  else engineOrNull()?.destroyPrimitive(handle);
}

export function opAppendChild(parent: number, child: number): void {
  const ring = activeRing();
  if (ring) ring.appendChild(parent, child);
  else engineOrNull()?.appendChild(parent, child);
}

export function opRemoveChild(parent: number, child: number): void {
  const ring = activeRing();
  if (ring) ring.removeChild(parent, child);
  else engineOrNull()?.removeChild(parent, child);
}

export function opInsertBefore(parent: number, child: number, before: number): void {
  const ring = activeRing();
  if (ring) ring.insertBefore(parent, child, before);
  else engineOrNull()?.insertBefore(parent, child, before);
}

export function opSetRoot(handle: number): void {
  const ring = activeRing();
  if (ring) ring.setRoot(handle);
  else engineOrNull()?.setRoot(handle);
}

export function resetTransport(): void {
  transport = null;
  cascadeOrderCache.clear();
}
