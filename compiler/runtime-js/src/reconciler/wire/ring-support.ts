import {VOCAB_VERSION} from "./interned-table.js";
import {RING_ENGINE_SURFACE as FIELD, RING_HEADER_BYTES, WIRE_VERSION} from "./opcodes.js";
import type {CrRingCapableEngine, CrRingSurface} from "./types.js";

export class RingOverflowError extends Error {
  constructor(needed: number, capacity: number) {
    super(`creact: a field of ${needed} bytes exceeds the ${capacity}-byte command ring`);
    this.name = "RingOverflowError";
  }
}

export class RingTablesFullError extends Error {
  constructor() {
    super("creact: the command ring's dynamic key/value tables are full");
    this.name = "RingTablesFullError";
  }
}

function numberFieldOr(value: unknown, fallback: number): number {
  return typeof value === "number" ? value : fallback;
}

function isRingBuffer(value: unknown): value is ArrayBufferLike {
  if (value instanceof ArrayBuffer) return true;

  return typeof SharedArrayBuffer !== "undefined" && value instanceof SharedArrayBuffer;
}

function methodOf<F>(engine: CrRingCapableEngine, name: string): F | null {
  const method = (engine as Record<string, unknown>)[name];

  return typeof method === "function" ? (method.bind(engine) as F) : null;
}

export function readRingSurface(engine: unknown): CrRingSurface | null {
  const capable = engine as CrRingCapableEngine | null | undefined;
  const ring = capable?.[FIELD.ring];
  if (!capable || !isRingBuffer(ring)) return null;

  const dataBase = numberFieldOr(capable[FIELD.dataBase], RING_HEADER_BYTES);

  return {
    ring,
    dataBase,
    capacity: numberFieldOr(capable[FIELD.capacity], ring.byteLength - dataBase),
    wireVersion: capable[FIELD.wireVersion],
    vocabVersion: capable[FIELD.vocabVersion],
    flush: methodOf(capable, FIELD.flush),
    putUtf8: methodOf(capable, FIELD.putUtf8),
  };
}

export function ringMismatch(surface: CrRingSurface): string | null {
  if (!surface.flush) return `the engine exposes ${FIELD.ring} but no ${FIELD.flush}()`;

  if (surface.wireVersion !== WIRE_VERSION) {
    return `ring wire version ${surface.wireVersion} does not match the runtime's ${WIRE_VERSION}`;
  }

  if (surface.vocabVersion !== VOCAB_VERSION) {
    return `ring vocabulary version ${surface.vocabVersion} does not match the runtime's ${VOCAB_VERSION}`;
  }

  return null;
}

export function exposesRing(engine: unknown): boolean {
  return engine != null && (engine as Record<string, unknown>)[FIELD.ring] !== undefined;
}
