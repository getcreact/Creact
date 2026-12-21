import {describe, expect, test} from "bun:test";

import {CrBlob} from "../src/globals/blob.js";
import {blobUrlRegistry} from "../src/globals/blob/url-registry.js";

describe("blobUrlRegistry", () => {
  test("registers a blob under a creact blob URL with a v4 UUID", () => {
    expect(blobUrlRegistry.register(new CrBlob(["x"]))).toMatch(/^blob:creact\/[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$/);
  });

  test("resolves a registered URL to its blob", () => {
    const blob = new CrBlob(["x"]);
    expect(blobUrlRegistry.get(blobUrlRegistry.register(blob))).toBe(blob);
  });

  test("ignores the fragment when resolving", () => {
    const blob = new CrBlob(["x"]);
    expect(blobUrlRegistry.get(`${blobUrlRegistry.register(blob)}#frag`)).toBe(blob);
  });

  test("gives every registration a new URL", () => {
    const blob = new CrBlob(["x"]);
    expect(blobUrlRegistry.register(blob)).not.toBe(blobUrlRegistry.register(blob));
  });

  test("forgets a revoked URL", () => {
    const url = blobUrlRegistry.register(new CrBlob(["x"]));
    blobUrlRegistry.revoke(url);
    expect(blobUrlRegistry.get(url)).toBeUndefined();
  });

  test("revoking twice is harmless", () => {
    const url = blobUrlRegistry.register(new CrBlob(["x"]));
    blobUrlRegistry.revoke(url);
    blobUrlRegistry.revoke(url);
    expect(blobUrlRegistry.get(url)).toBeUndefined();
  });

  test("revoking an unknown URL leaves registered blobs alone", () => {
    const blob = new CrBlob(["x"]);
    const url = blobUrlRegistry.register(blob);
    blobUrlRegistry.revoke("blob:creact/unknown");
    expect(blobUrlRegistry.get(url)).toBe(blob);
  });
});
