import {describe, expect, test} from "bun:test";

import {CrAbortController} from "../src/globals/abort-controller.js";
import {CrRequest} from "../src/globals/fetch/request.js";
import {CrURL} from "../src/globals/url.js";
import {rejection} from "./support/rejection.js";
import {thrown} from "./support/thrown.js";

function withLocation(href: string, run: () => void): void {
  const scope = globalThis as {location?: unknown};
  const saved = scope.location;
  scope.location = {href};
  try {
    run();
  } finally {
    if (saved === undefined) delete scope.location;
    else scope.location = saved;
  }
}

function postRequest(body: string): CrRequest {
  return new CrRequest("https://x.test/", {method: "POST", body});
}

describe("Request construction", () => {
  test("a standard method is upper-cased", () => {
    expect(new CrRequest("https://x.test/", {method: "post", body: "x"}).method).toBe("POST");
  });

  test("a non-standard method keeps its case", () => {
    expect(new CrRequest("https://x.test/", {method: "patch", body: "x"}).method).toBe("patch");
  });

  test.each(["CONNECT", "trace", "TRACK", "bad method"])("rejects the method %p", (method) => {
    expect(() => new CrRequest("https://x.test/", {method})).toThrow(TypeError);
  });

  test.each(["GET", "HEAD"])("rejects a %s request with a body", (method) => {
    expect(() => new CrRequest("https://x.test/", {method, body: "x"})).toThrow(TypeError);
  });

  test("reports the defaults", () => {
    const request = new CrRequest("https://x.test/a#frag");

    expect({
      url: request.url,
      method: request.method,
      redirect: request.redirect,
      credentials: request.credentials,
      mode: request.mode,
      cache: request.cache,
      referrer: request.referrer,
      integrity: request.integrity,
      keepalive: request.keepalive,
      aborted: request.signal.aborted,
      body: request.body,
      bodyUsed: request.bodyUsed,
    }).toEqual({
      url: "https://x.test/a#frag",
      method: "GET",
      redirect: "follow",
      credentials: "same-origin",
      mode: "cors",
      cache: "default",
      referrer: "about:client",
      integrity: "",
      keepalive: false,
      aborted: false,
      body: null,
      bodyUsed: false,
    });
  });

  test("takes a URL object and the accepted options", () => {
    const request = new CrRequest(new CrURL("https://x.test/"), {
      redirect: "manual",
      credentials: "include",
      mode: "no-cors",
      cache: "no-store",
      integrity: "sha256-x",
      keepalive: true,
    });

    expect([request.redirect, request.credentials, request.mode, request.cache, request.integrity, request.keepalive]).toEqual([
      "manual",
      "include",
      "no-cors",
      "no-store",
      "sha256-x",
      true,
    ]);
  });

  test.each([{redirect: "nope"}, {mode: "navigate"}])("rejects the option %p", (init) => {
    expect(() => new CrRequest("https://x.test/", init)).toThrow(TypeError);
  });

  test("a relative URL without location throws a TypeError naming the missing base", () => {
    const error = thrown(() => new CrRequest("/api"));

    expect(error).toBeInstanceOf(TypeError);
    expect(error.message).toContain("fetch: relative URL needs a base");
  });

  test("a relative URL resolves against location.href", () => {
    withLocation("https://app.test/dir/page", () => {
      expect(new CrRequest("api?x=1").url).toBe("https://app.test/dir/api?x=1");
    });
  });

  test("rejects URLs with credentials", () => {
    expect(() => new CrRequest("https://u:p@x.test/")).toThrow(TypeError);
  });

  test("a non-signal signal option throws TypeError", () => {
    expect(() => new CrRequest("https://x.test/", {signal: {} as never})).toThrow(TypeError);
  });
});

describe("Request body", () => {
  test("the body sets the content type", () => {
    expect(postRequest("hi").headers.get("content-type")).toBe("text/plain;charset=UTF-8");
  });

  test("an explicit content type is kept", () => {
    const request = new CrRequest("https://x.test/", {method: "POST", body: "{}", headers: {"Content-Type": "application/json"}});

    expect(request.headers.get("content-type")).toBe("application/json");
  });

  test("text reads the body and marks it used", async () => {
    const request = postRequest("hi");

    expect(await request.text()).toBe("hi");
    expect(request.bodyUsed).toBe(true);
  });

  test("a second read rejects with TypeError", async () => {
    const request = postRequest("x");
    await request.text();

    expect(await rejection(request.text())).toBeInstanceOf(TypeError);
  });
});

describe("Request copies", () => {
  function sourceRequest(): CrRequest {
    return new CrRequest("https://x.test/", {method: "PUT", body: "data", headers: {"x-a": "1"}});
  }

  test("a copy keeps the method and takes the new headers", () => {
    const copy = new CrRequest(sourceRequest(), {headers: {"x-b": "2"}});

    expect([copy.method, copy.headers.get("x-b"), copy.headers.has("x-a")]).toEqual(["PUT", "2", false]);
  });

  test("a copy takes over the body of the source", async () => {
    const source = sourceRequest();

    const copy = new CrRequest(source);

    expect(source.bodyUsed).toBe(true);
    expect(await copy.text()).toBe("data");
  });

  test("copying a request whose body was taken throws TypeError", () => {
    const source = sourceRequest();
    new CrRequest(source);

    expect(() => new CrRequest(source)).toThrow(TypeError);
  });

  test("clone copies the body", async () => {
    const source = postRequest("data");

    const clone = source.clone();

    expect([await clone.text(), await source.text()]).toEqual(["data", "data"]);
  });

  test("clone refuses a used body", async () => {
    const source = postRequest("data");
    await source.text();

    expect(() => source.clone()).toThrow(TypeError);
  });

  test("its signal follows the given signal without being it", () => {
    const controller = new CrAbortController();
    const request = new CrRequest("https://x.test/", {signal: controller.signal});

    controller.abort("why");

    expect(request.signal).not.toBe(controller.signal);
    expect([request.signal.aborted, request.signal.reason]).toEqual([true, "why"]);
  });
});
