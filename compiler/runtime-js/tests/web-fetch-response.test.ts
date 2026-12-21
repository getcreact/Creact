import {describe, expect, test} from "bun:test";

import {CrBlob} from "../src/globals/blob.js";
import {CrResponse} from "../src/globals/fetch/response.js";
import {CrFormData} from "../src/globals/form-data.js";
import {CrURLSearchParams} from "../src/globals/url/search-params.js";
import {rejection} from "./support/rejection.js";
import {thrown} from "./support/thrown.js";

function withoutReadableStream(run: () => void): void {
  const scope = globalThis as {ReadableStream?: unknown};
  const saved = scope.ReadableStream;
  delete scope.ReadableStream;
  try {
    run();
  } finally {
    scope.ReadableStream = saved;
  }
}

describe("Response construction", () => {
  test("a new response is a 200 ok default response", () => {
    const response = new CrResponse("x");

    expect([response.status, response.ok, response.statusText, response.type, response.url, response.redirected]).toEqual([200, true, "", "default", "", false]);
  });

  test("a 404 is not ok", () => {
    expect(new CrResponse(null, {status: 404}).ok).toBe(false);
  });

  test.each([199, 600])("status %i throws RangeError", (status) => {
    expect(() => new CrResponse(null, {status})).toThrow(RangeError);
  });

  test("a body on a 204 throws TypeError", () => {
    expect(() => new CrResponse("x", {status: 204})).toThrow(TypeError);
  });

  test("a statusText with a newline throws TypeError", () => {
    expect(() => new CrResponse(null, {statusText: "a\nb"})).toThrow(TypeError);
  });
});

describe("Response body", () => {
  test("json reads the body and marks it used", async () => {
    const response = new CrResponse('{"a":1}');

    expect(await response.json()).toEqual({a: 1});
    expect(response.bodyUsed).toBe(true);
  });

  test("a second read rejects with TypeError", async () => {
    const response = new CrResponse("x");
    await response.text();

    expect(await rejection(response.text())).toBeInstanceOf(TypeError);
  });

  test("body is null without a body", () => {
    expect(new CrResponse().body).toBeNull();
  });

  test("body is one stream holding the whole body", async () => {
    const response = new CrResponse("streamed");
    const body = response.body as ReadableStream<Uint8Array>;

    expect(response.body).toBe(body);
    expect(response.bodyUsed).toBe(false);
    expect(await new Response(body).text()).toBe("streamed");
  });

  test("reading the stream uses the body", async () => {
    const response = new CrResponse("streamed");
    await new Response(response.body as ReadableStream<Uint8Array>).text();

    expect(response.bodyUsed).toBe(true);
    expect(await rejection(response.text())).toBeInstanceOf(TypeError);
  });

  test("body names the buffered readers when the engine has no ReadableStream", () => {
    withoutReadableStream(() => {
      const error = thrown(() => new CrResponse("x").body);

      expect(error).toBeInstanceOf(TypeError);
      expect(error.message).toContain("no ReadableStream");
      expect(error.message).toContain("text()");
    });
  });

  test("an empty body reads as empty without being used", async () => {
    const response = new CrResponse();

    expect(await response.text()).toBe("");
    expect(response.bodyUsed).toBe(false);
    expect((await response.arrayBuffer()).byteLength).toBe(0);
  });

  test("arrayBuffer reads the bytes", async () => {
    expect(new Uint8Array(await new CrResponse(new Uint8Array([1, 2])).arrayBuffer())).toEqual(new Uint8Array([1, 2]));
  });

  test("bytes reads the bytes", async () => {
    expect(await new CrResponse(new Uint8Array([3])).bytes()).toEqual(new Uint8Array([3]));
  });

  test("blob reads the body with a lower-cased type", async () => {
    const blob = await new CrResponse("hey", {headers: {"Content-Type": "Text/Plain"}}).blob();

    expect(blob).toBeInstanceOf(CrBlob);
    expect(blob.type).toBe("text/plain");
    expect(await blob.text()).toBe("hey");
  });

  test("text strips a UTF-8 BOM", async () => {
    expect(await new CrResponse(new Uint8Array([0xef, 0xbb, 0xbf, 0x61])).text()).toBe("a");
  });

  test("formData parses a urlencoded body", async () => {
    const form = await new CrResponse(new CrURLSearchParams("a=1&b=x+y")).formData();

    expect([...form]).toEqual([
      ["a", "1"],
      ["b", "x y"],
    ]);
  });

  test("formData parses a multipart body", async () => {
    const form = new CrFormData();
    form.append("f", "v");

    expect((await new CrResponse(form).formData()).get("f")).toBe("v");
  });

  test("formData rejects a plain text body", async () => {
    expect(await rejection(new CrResponse("x").formData())).toBeInstanceOf(TypeError);
  });
});

describe("Response clone", () => {
  test("copies status, statusText and headers", () => {
    const clone = new CrResponse("x", {status: 201, statusText: "Created", headers: {a: "1"}}).clone();

    expect([clone.status, clone.statusText, clone.headers.get("a")]).toEqual([201, "Created", "1"]);
  });

  test("both copies read the body", async () => {
    const response = new CrResponse("x");

    const clone = response.clone();

    expect([await clone.text(), await response.text()]).toEqual(["x", "x"]);
  });

  test("refuses a used body", async () => {
    const response = new CrResponse("x");
    await response.text();

    expect(() => response.clone()).toThrow(TypeError);
  });
});

describe("Response factories", () => {
  test("error builds a network error response", () => {
    const response = CrResponse.error();

    expect([response.type, response.status, response.ok]).toEqual(["error", 0, false]);
  });

  test("redirect sets the status and location", () => {
    const response = CrResponse.redirect("https://x.test/next", 301);

    expect([response.status, response.headers.get("location")]).toEqual([301, "https://x.test/next"]);
  });

  test("redirect with a non-redirect status throws RangeError", () => {
    expect(() => CrResponse.redirect("https://x.test/", 200)).toThrow(RangeError);
  });

  test("json serializes the data with a JSON content type and the given init", async () => {
    const response = CrResponse.json({a: [1]}, {status: 202, headers: {"x-a": "1"}});

    expect([response.status, response.headers.get("content-type"), response.headers.get("x-a")]).toEqual([202, "application/json", "1"]);
    expect(await response.json()).toEqual({a: [1]});
  });

  test("json of undefined throws TypeError", () => {
    expect(() => CrResponse.json(undefined)).toThrow(TypeError);
  });
});

describe("Response.redirect status", () => {
  test("redirect converts its status as an unsigned short", () => {
    expect(CrResponse.redirect("https://x.test/", 302 + 65536).status).toBe(302);
  });
});
