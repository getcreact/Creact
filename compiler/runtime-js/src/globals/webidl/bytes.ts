import {platformShim} from "../platform-shim.js";

export function concatBytes(chunks: readonly Uint8Array[]): Uint8Array {
  if (chunks.length === 1) return chunks[0];

  let size = 0;
  for (const chunk of chunks) size += chunk.length;
  const bytes = new Uint8Array(size);
  let offset = 0;
  for (const chunk of chunks) {
    bytes.set(chunk, offset);
    offset += chunk.length;
  }

  return bytes;
}

type CrRandomFill = (bytes: Uint8Array) => unknown;

function randomFill(): CrRandomFill | null {
  const crypto = (globalThis as {crypto?: {getRandomValues?: CrRandomFill}}).crypto;
  const getRandomValues = crypto?.getRandomValues;
  if (typeof getRandomValues === "function") return (bytes) => getRandomValues.call(crypto, bytes);

  const shim = platformShim();

  return shim ? (bytes) => shim.getRandomValues(bytes) : null;
}

export function randomBytes(length: number): Uint8Array {
  const fill = randomFill();
  if (!fill) {
    throw new Error("creact: no random source. The host must provide crypto.getRandomValues.");
  }

  const bytes = new Uint8Array(length);
  fill(bytes);

  return bytes;
}

export function bufferSourceView(value: unknown): Uint8Array | null {
  if (value instanceof ArrayBuffer) return new Uint8Array(value);

  if (ArrayBuffer.isView(value)) return new Uint8Array(value.buffer, value.byteOffset, value.byteLength);

  return null;
}
