import {CrDOMException} from "./dom-exception.js";
import {platformShim} from "./platform-shim.js";
import {UUID_BYTES, uuidV4} from "./uuid.js";
import {executing} from "./webidl/args.js";
import {defineTag, installMissing} from "./webidl/define.js";

const MAX_BYTES = 65536;

type CrIntegerArray = Int8Array | Uint8Array | Uint8ClampedArray | Int16Array | Uint16Array | Int32Array | Uint32Array | BigInt64Array | BigUint64Array;

const INTEGER_ARRAYS: readonly (new (...args: never[]) => CrIntegerArray)[] = [
  Int8Array,
  Uint8Array,
  Uint8ClampedArray,
  Int16Array,
  Uint16Array,
  Int32Array,
  Uint32Array,
  BigInt64Array,
  BigUint64Array,
];

function isIntegerArray(value: unknown): value is CrIntegerArray {
  return INTEGER_ARRAYS.some((arrayType) => value instanceof arrayType);
}

function fillRandom(bytes: Uint8Array): void {
  const shim = platformShim();
  if (!shim) {
    throw new CrDOMException("crypto: the host provides no random source", "OperationError");
  }

  shim.getRandomValues(bytes);
}

const GET_RANDOM_VALUES = executing("getRandomValues", "Crypto");

export class CrCrypto {
  getRandomValues<T extends ArrayBufferView | null>(array: T): T {
    if (!ArrayBuffer.isView(array)) {
      throw new TypeError(`${GET_RANDOM_VALUES}: parameter 1 is not of type 'ArrayBufferView'.`);
    }

    if (!isIntegerArray(array)) {
      throw new CrDOMException(`${GET_RANDOM_VALUES}: The provided ArrayBufferView is not an integer array type.`, "TypeMismatchError");
    }

    if (array.byteLength > MAX_BYTES) {
      throw new CrDOMException(
        `${GET_RANDOM_VALUES}: The ArrayBufferView's byte length (${array.byteLength}) exceeds the number of bytes of entropy available via this API (${MAX_BYTES}).`,
        "QuotaExceededError",
      );
    }

    fillRandom(new Uint8Array(array.buffer, array.byteOffset, array.byteLength));

    return array;
  }

  randomUUID(): string {
    const bytes = new Uint8Array(UUID_BYTES);
    fillRandom(bytes);

    return uuidV4(bytes);
  }
}

defineTag(CrCrypto.prototype, "Crypto");

export function installCrypto(globals: object): void {
  const target = globals as {crypto?: {getRandomValues?: unknown}};
  if (typeof target.crypto?.getRandomValues === "function" || !platformShim()) return;

  target.crypto = new CrCrypto();
  installMissing(globals, {Crypto: CrCrypto});
}
