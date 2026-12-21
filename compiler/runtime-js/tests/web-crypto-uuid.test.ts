import {afterEach, describe, expect, test} from "bun:test";

import {CrCrypto} from "../src/globals/crypto.js";
import {CrDOMException} from "../src/globals/dom-exception.js";
import {uuidV4} from "../src/globals/uuid.js";
import {installCountingRandomPlatform, removeRandomPlatform} from "./support/counting-random-platform.js";
import {installFakePlatform, uninstallFakePlatform} from "./support/fake-platform.js";
import {thrown} from "./support/thrown.js";

const UUID_V4 = /^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$/;

describe("uuidV4", () => {
  test.each([
    ["counting bytes", Uint8Array.from({length: 16}, (_, index) => index * 0x11), "00112233-4455-4677-8899-aabbccddeeff"],
    ["all ones", new Uint8Array(16).fill(0xff), "ffffffff-ffff-4fff-bfff-ffffffffffff"],
    ["all zeros", new Uint8Array(16), "00000000-0000-4000-8000-000000000000"],
  ] as [string, Uint8Array, string][])("formats %s as 8-4-4-4-12 hex with version 4 and variant 10", (_, bytes, uuid) => {
    expect(uuidV4(bytes)).toBe(uuid);
  });

  test("writes the version and variant bits into the given bytes", () => {
    const bytes = new Uint8Array(16).fill(0xff);
    uuidV4(bytes);
    expect([bytes[6], bytes[8]]).toEqual([0x4f, 0xbf]);
  });
});

describe("CrCrypto.randomUUID", () => {
  afterEach(removeRandomPlatform);

  test("formats the bytes the host gave", () => {
    installCountingRandomPlatform();
    expect(new CrCrypto().randomUUID()).toBe("01020304-0506-4708-890a-0b0c0d0e0f10");
  });

  test("gives a different v4 UUID on every call", () => {
    installFakePlatform();
    const crypto = new CrCrypto();
    const ids = Array.from({length: 50}, () => crypto.randomUUID());
    uninstallFakePlatform();
    expect(new Set(ids).size).toBe(50);
    expect(ids.filter((id) => !UUID_V4.test(id))).toEqual([]);
  });

  test("throws an OperationError once the host source is gone", () => {
    installCountingRandomPlatform();
    const crypto = new CrCrypto();
    removeRandomPlatform();
    const error = thrown(() => crypto.randomUUID());
    expect(error).toBeInstanceOf(CrDOMException);
    expect(error.name).toBe("OperationError");
  });
});
