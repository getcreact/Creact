import {noteEventListener} from "../reconciler/event-interest.js";
import type {CrInstance} from "../reconciler/instance-types.js";
import {syncSubscription} from "./routed-events.js";
import type {CrDomListener, CrDomListenerOptions, CrListenerEntry, CrListenerKey} from "./types.js";

interface CrAbortSignalLike {
  readonly aborted?: boolean;
  addEventListener?(type: string, listener: () => void): void;
}

export const DOCUMENT_KEY: unique symbol = Symbol("creact.document");

const registry = new Map<CrListenerKey, Map<string, CrListenerEntry[]>>();

const listenedTypes = new Map<string, number>();

function captureFlag(options: CrDomListenerOptions | undefined): boolean {
  return typeof options === "boolean" ? options : !!options?.capture;
}

function signalOf(options: CrDomListenerOptions | undefined): CrAbortSignalLike | undefined {
  return typeof options === "object" ? (options.signal as CrAbortSignalLike | undefined) : undefined;
}

function isSameListener(entry: CrListenerEntry, listener: CrDomListener, capture: boolean): boolean {
  return entry.listener === listener && entry.capture === capture;
}

function countListeners(type: string, delta: number): void {
  const count = (listenedTypes.get(type) ?? 0) + delta;
  if (count > 0) listenedTypes.set(type, count);
  else listenedTypes.delete(type);
}

export function addElementListener(key: CrListenerKey, type: string, listener: CrDomListener, options?: CrDomListenerOptions): void {
  const signal = signalOf(options);
  if (signal?.aborted) return;

  const capture = captureFlag(options);
  const byType = registry.get(key) ?? new Map<string, CrListenerEntry[]>();
  const list = byType.get(type) ?? [];
  if (list.some((entry) => isSameListener(entry, listener, capture))) return;

  const flags = typeof options === "object" ? options : undefined;
  list.push({listener, capture, once: !!flags?.once, passive: !!flags?.passive});
  byType.set(type, list);
  registry.set(key, byType);
  countListeners(type, 1);
  noteEventListener(type);
  signal?.addEventListener?.("abort", () => removeElementListener(key, type, listener, options));
  syncSubscription();
}

export function removeElementListener(key: CrListenerKey, type: string, listener: CrDomListener, options?: CrDomListenerOptions): void {
  const byType = registry.get(key);
  const list = byType?.get(type);
  if (!byType || !list) return;

  const capture = captureFlag(options);
  const kept = list.filter((entry) => !isSameListener(entry, listener, capture));
  countListeners(type, kept.length - list.length);
  if (kept.length > 0) byType.set(type, kept);
  else byType.delete(type);

  if (byType.size === 0) registry.delete(key);

  syncSubscription();
}

export function listenersFor(key: CrListenerKey, type: string): readonly CrListenerEntry[] {
  return registry.get(key)?.get(type) ?? [];
}

export function isRegistered(key: CrListenerKey, type: string, entry: CrListenerEntry): boolean {
  return listenersFor(key, type).includes(entry);
}

export function isListenedType(type: string): boolean {
  return listenedTypes.has(type);
}

export function hasElementListeners(): boolean {
  return registry.size > 0;
}

export function forgetListenersOf(node: CrInstance): boolean {
  const byType = registry.get(node);
  if (!byType) return false;

  for (const [type, list] of byType) countListeners(type, -list.length);

  return registry.delete(node);
}

export function clearListeners(): void {
  registry.clear();
  listenedTypes.clear();
}
