import {BUILTIN, brand, NO_BRAND} from "../webidl/brand.js";
import {cloneError} from "./errors.js";

export interface CrResizableBuffer extends ArrayBuffer {
  readonly resizable?: boolean;
  readonly maxByteLength?: number;
  readonly detached?: boolean;
  readonly transfer?: () => ArrayBuffer;
}

type CrResizableBufferConstructor = new (length: number, options: {maxByteLength?: number}) => ArrayBuffer;

export function isArrayBuffer(value: object): value is CrResizableBuffer {
  return brand(BUILTIN.bufferLength, value) !== NO_BRAND;
}

export function cloneBuffer(buffer: CrResizableBuffer): ArrayBuffer {
  if (buffer.detached) throw cloneError("A detached ArrayBuffer");

  if (!buffer.resizable) return buffer.slice(0);

  const ResizableBuffer = ArrayBuffer as unknown as CrResizableBufferConstructor;
  const copy = new ResizableBuffer(buffer.byteLength, {maxByteLength: buffer.maxByteLength});
  new Uint8Array(copy).set(new Uint8Array(buffer));

  return copy;
}
