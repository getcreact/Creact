import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {CrBlob} from "../src/globals/blob.js";
import {crFetch} from "../src/globals/fetch.js";
import {CrURL} from "../src/globals/url.js";
import {installFakePlatform, uninstallFakePlatform} from "./support/fake-platform.js";
import type {FakePlatform} from "./support/fake-platform-types.js";
import {rejection} from "./support/rejection.js";

let fake: FakePlatform;

beforeEach(() => {
  fake = installFakePlatform();
});

afterEach(() => {
  uninstallFakePlatform();
});

async function withObjectUrl(blob: CrBlob, run: (url: string) => Promise<void>): Promise<void> {
  const url = CrURL.createObjectURL(blob);
  try {
    await run(url);
  } finally {
    CrURL.revokeObjectURL(url);
  }
}

describe("fetch of local URLs", () => {
  test("a data: URL is answered locally with its type", async () => {
    const response = await crFetch("data:application/json,%7B%22a%22%3A1%7D");

    expect(response.headers.get("content-type")).toBe("application/json");
    expect(await response.json()).toEqual({a: 1});
    expect(fake.httpCalls).toHaveLength(0);
  });

  test("a blob: URL is answered locally with its type and length", async () => {
    await withObjectUrl(new CrBlob(["blob body"], {type: "text/plain"}), async (url) => {
      const response = await crFetch(url);

      expect([response.headers.get("content-type"), response.headers.get("content-length")]).toEqual(["text/plain", "9"]);
      expect(await response.text()).toBe("blob body");
    });
    expect(fake.httpCalls).toHaveLength(0);
  });

  test("a revoked blob: URL rejects with TypeError", async () => {
    let revoked = "";
    await withObjectUrl(new CrBlob(["x"]), async (url) => {
      revoked = url;
    });

    expect(await rejection(crFetch(revoked))).toBeInstanceOf(TypeError);
  });
});

describe("fetch input errors", () => {
  test.each([
    ["an unsupported scheme", "ftp://x.test/", undefined],
    ["a relative URL without a base", "relative", undefined],
    ["a GET with a body", "https://x.test/", {method: "GET", body: "x"}],
  ])("rejects %s with TypeError", async (_label, url, init) => {
    expect(await rejection(crFetch(url, init))).toBeInstanceOf(TypeError);
  });

  test("rejects when the host has no HTTP sink", async () => {
    installFakePlatform({http: false});

    expect(await rejection(crFetch("https://api.test/"))).toMatchObject({message: "fetch is not available: the host installed no HTTP sink (creact_host_set_http)"});
  });

  test("rejects without a host", async () => {
    uninstallFakePlatform();

    expect(await rejection(crFetch("https://api.test/"))).toMatchObject({message: expect.stringContaining("no HTTP sink")});
  });
});
