import {describe, expect, test} from "bun:test";

import {bufferSourceView, concatBytes, randomBytes} from "../src/globals/webidl/bytes.js";
import {withGlobal} from "./support/global-override.js";

function viewOf(source: unknown): Uint8Array {
  const view = bufferSourceView(source);
  if (view === null) throw new Error("expected a buffer source view");

  return view;
}

describe("concatBytes", () => {
  test("joins nothing into an empty array", () => {
    expect(concatBytes([])).toEqual(new Uint8Array(0));
  });

  test("joins chunks in order", () => {
    expect(concatBytes([new Uint8Array([1, 2]), new Uint8Array(0), new Uint8Array([3])])).toEqual(new Uint8Array([1, 2, 3]));
  });

  test("returns a single chunk as is", () => {
    const only = new Uint8Array([7, 8]);
    expect(concatBytes([only])).toBe(only);
  });
});

describe("bufferSourceView", () => {
  const buffer = new ArrayBuffer(8);

  test("views a whole ArrayBuffer without copying", () => {
    const view = viewOf(buffer);
    expect(view.buffer).toBe(buffer);
    expect([view.byteOffset, view.byteLength]).toEqual([0, 8]);
  });

  test("views the bytes of a typed array without copying", () => {
    const view = viewOf(new Uint16Array(buffer, 2, 2));
    expect(view.buffer).toBe(buffer);
    expect([view.byteOffset, view.byteLength]).toEqual([2, 4]);
  });

  test("views the bytes of a DataView without copying", () => {
    const view = viewOf(new DataView(buffer, 4, 3));
    expect(view.buffer).toBe(buffer);
    expect([view.byteOffset, view.byteLength]).toEqual([4, 3]);
  });

  test.each(["text", null, [1, 2]])("rejects %p", (source) => {
    expect(bufferSourceView(source)).toBeNull();
  });
});

describe("randomBytes", () => {
  test.each([0, 16])("returns %p bytes", (length) => {
    expect(randomBytes(length).length).toBe(length);
  });

  test("uses crypto.getRandomValues when present", () => {
    withGlobal("crypto", {getRandomValues: (bytes: Uint8Array) => bytes.fill(7)}, () => {
      expect(randomBytes(4)).toEqual(new Uint8Array([7, 7, 7, 7]));
    });
  });

  test("uses the platform random source when crypto is missing", () => {
    withGlobal("crypto", undefined, () => {
      withGlobal("__cr_platform", {getRandomValues: (bytes: Uint8Array) => bytes.fill(9)}, () => {
        expect(randomBytes(3)).toEqual(new Uint8Array([9, 9, 9]));
      });
    });
  });

  test("throws instead of using a weak source when no random source exists", () => {
    withGlobal("crypto", undefined, () => {
      withGlobal("__cr_platform", undefined, () => {
        expect(() => randomBytes(16)).toThrow("no random source");
      });
    });
  });

  test("lets a failing crypto.getRandomValues throw", () => {
    const broken = {
      getRandomValues: () => {
        throw new Error("no entropy");
      },
    };
    withGlobal("crypto", broken, () => {
      expect(() => randomBytes(16)).toThrow("no entropy");
    });
  });
});
