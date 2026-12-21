import {utf8Decode} from "./encoding/decoders.js";
import {utf8Encode} from "./encoding/utf8.js";
import {constructing, isIterable} from "./webidl/args.js";
import {internalSlot} from "./webidl/brand.js";
import {bufferSourceView, concatBytes} from "./webidl/bytes.js";
import {defineTag} from "./webidl/define.js";

export type CrBlobPart = string | ArrayBuffer | ArrayBufferView | CrBlob;

export interface CrBlobOptions {
  readonly type?: string;
  readonly endings?: "transparent" | "native";
}

interface BlobData {
  readonly bytes: Uint8Array;
  readonly type: string;
}

const blobData = new WeakMap<object, BlobData>();

function dataOf(blob: unknown): BlobData {
  return internalSlot(blobData, blob, "a Blob");
}

function normalizeType(type: unknown): string {
  if (type === undefined) return "";

  const text = String(type);

  return /[^\x20-\x7e]/.test(text) ? "" : text.toLowerCase();
}

function partBytes(part: unknown): Uint8Array {
  return blobData.get(part as object)?.bytes ?? bufferSourceView(part) ?? utf8Encode(String(part));
}

function copyOfLoneBuffer(parts: readonly unknown[]): Uint8Array | undefined {
  return parts.length === 1 ? bufferSourceView(parts[0])?.slice() : undefined;
}

function collectParts(parts: unknown): Uint8Array {
  if (parts === undefined) return new Uint8Array(0);

  if (!isIterable(parts)) {
    throw new TypeError(`${constructing("Blob")}: The provided value cannot be converted to a sequence.`);
  }

  const list = Array.from(parts);

  return copyOfLoneBuffer(list) ?? concatBytes(list.map(partBytes));
}

function checkEndings(endings: unknown): void {
  if (endings !== undefined && endings !== "transparent" && endings !== "native") {
    throw new TypeError(`${constructing("Blob")}: The provided value '${String(endings)}' is not a valid enum value of type EndingType.`);
  }
}

function relativeIndex(value: number | undefined, size: number, fallback: number): number {
  if (value === undefined) return fallback;

  const index = Math.trunc(Number(value)) || 0;

  return index < 0 ? Math.max(size + index, 0) : Math.min(index, size);
}

function settle<T>(read: () => T): Promise<T> {
  try {
    return Promise.resolve(read());
  } catch (error) {
    return Promise.reject(error);
  }
}

export function decodeText(bytes: Uint8Array): string {
  const text = utf8Decode(bytes);

  return text.charCodeAt(0) === 0xfeff ? text.slice(1) : text;
}

export class CrBlob {
  constructor(parts?: Iterable<CrBlobPart>, options?: CrBlobOptions) {
    checkEndings(options?.endings);
    blobData.set(this, {bytes: collectParts(parts), type: normalizeType(options?.type)});
  }

  get size(): number {
    return dataOf(this).bytes.length;
  }

  get type(): string {
    return dataOf(this).type;
  }

  slice(start?: number, end?: number, contentType?: string): CrBlob {
    const {bytes} = dataOf(this);
    const from = relativeIndex(start, bytes.length, 0);
    const to = relativeIndex(end, bytes.length, bytes.length);

    return blobFromBytes(bytes.subarray(from, Math.max(from, to)), contentType);
  }

  text(): Promise<string> {
    return settle(() => decodeText(dataOf(this).bytes));
  }

  arrayBuffer(): Promise<ArrayBuffer> {
    return settle(() => dataOf(this).bytes.slice().buffer as ArrayBuffer);
  }

  bytes(): Promise<Uint8Array> {
    return settle(() => dataOf(this).bytes.slice());
  }
}

defineTag(CrBlob.prototype, "Blob");

export function adoptBytes<B extends CrBlob>(blob: B, bytes: Uint8Array, type: string | undefined): B {
  blobData.set(blob, {bytes, type: normalizeType(type)});

  return blob;
}

export function blobFromBytes(bytes: Uint8Array, type?: string): CrBlob {
  return adoptBytes(new CrBlob(), bytes, type);
}

export function isBlob(value: unknown): value is CrBlob {
  return blobData.has(value as object);
}

export function blobBytes(blob: CrBlob): Uint8Array {
  return dataOf(blob).bytes;
}
