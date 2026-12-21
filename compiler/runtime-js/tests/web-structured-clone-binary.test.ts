import {describe, expect, test} from "bun:test";

import {clone} from "./support/structured-clone-calls.js";

type ResizableArrayBuffer = ArrayBuffer & {resizable: boolean; maxByteLength: number};

const ResizableBuffer = ArrayBuffer as unknown as new (length: number, options: {maxByteLength: number}) => ResizableArrayBuffer;

const TYPED_ARRAY_KINDS = [Int8Array, Uint8Array, Uint8ClampedArray, Int16Array, Uint16Array, Int32Array, Uint32Array, Float32Array, Float64Array];

describe("crStructuredClone buffers", () => {
  test("an ArrayBuffer is copied", () => {
    const buffer = new Uint8Array([1, 2, 3]).buffer;
    const copy = clone(buffer);
    expect(copy).not.toBe(buffer);
    expect(Array.from(new Uint8Array(copy))).toEqual([1, 2, 3]);
  });

  test("a resizable ArrayBuffer stays resizable", () => {
    const buffer = new ResizableBuffer(4, {maxByteLength: 16});
    new Uint8Array(buffer).set([1, 2, 3, 4]);
    const copy = clone(buffer);
    expect([copy.resizable, copy.maxByteLength]).toEqual([true, 16]);
    expect(Array.from(new Uint8Array(copy))).toEqual([1, 2, 3, 4]);
  });
});

describe("crStructuredClone views", () => {
  test.each(TYPED_ARRAY_KINDS.map((Kind): [string, (typeof TYPED_ARRAY_KINDS)[number]] => [Kind.name, Kind]))("a %s keeps its offset, length and whole buffer", (_, Kind) => {
    const view = new Kind(new ArrayBuffer(32), 8, 2);
    view[0] = 7;
    view[1] = 9;
    const copy = clone(view);
    expect(copy).toBeInstanceOf(Kind);
    expect([copy.byteOffset, copy.length, copy.buffer.byteLength]).toEqual([8, 2, 32]);
    expect(Array.from(copy)).toEqual([7, 9]);
  });

  test("a BigInt64Array keeps its values", () => {
    expect(Array.from(clone(new BigInt64Array([1n, -2n])))).toEqual([1n, -2n]);
  });

  test("a BigUint64Array keeps its values", () => {
    expect(Array.from(clone(new BigUint64Array([3n])))).toEqual([3n]);
  });

  test("a DataView keeps its offset, length and data", () => {
    const view = new DataView(new ArrayBuffer(8), 2, 4);
    view.setUint16(0, 0xbeef);
    const copy = clone(view);
    expect(copy).toBeInstanceOf(DataView);
    expect([copy.byteOffset, copy.byteLength, copy.getUint16(0)]).toEqual([2, 4, 0xbeef]);
  });

  test("views over one buffer still share one copied buffer", () => {
    const buffer = new ArrayBuffer(8);
    const first = new Uint8Array(buffer, 0, 4);
    const copy = clone({first, second: new Uint8Array(buffer, 4, 4), buffer});
    expect(copy.first.buffer).toBe(copy.second.buffer);
    expect(copy.first.buffer).toBe(copy.buffer);
    copy.first[0] = 5;
    expect(new Uint8Array(copy.buffer)[0]).toBe(5);
    expect(first[0]).toBe(0);
  });
});

describe("crStructuredClone transfer", () => {
  test("detaches the original buffer", () => {
    const buffer = new Uint8Array([1, 2, 3]).buffer as ArrayBuffer & {detached: boolean};
    clone({view: new Uint8Array(buffer)}, {transfer: [buffer]});
    expect([buffer.byteLength, buffer.detached]).toEqual([0, true]);
  });

  test("the clone keeps the transferred data", () => {
    const buffer = new Uint8Array([1, 2, 3]).buffer;
    const copy = clone({view: new Uint8Array(buffer)}, {transfer: [buffer]});
    expect(Array.from(copy.view)).toEqual([1, 2, 3]);
  });

  test("detaches a buffer that is not part of the value", () => {
    const buffer = new ArrayBuffer(4);
    clone(1, {transfer: [buffer]});
    expect(buffer.byteLength).toBe(0);
  });
});
