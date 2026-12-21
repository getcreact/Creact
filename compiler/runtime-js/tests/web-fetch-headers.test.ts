import {describe, expect, test} from "bun:test";

import {CrBlob} from "../src/globals/blob.js";
import {utf8Decode} from "../src/globals/encoding/decoders.js";
import {CrHeaders} from "../src/globals/fetch/headers.js";
import {CrResponse} from "../src/globals/fetch/response.js";
import decodeDataUrl from "../src/globals/fetch/data-url.js";
import {extractBody} from "../src/globals/fetch/body.js";
import {CrFormData} from "../src/globals/form-data.js";
import {CrURLSearchParams} from "../src/globals/url/search-params.js";

function decodedDataUrl(url: string): {type: string; text: string} {
  const decoded = decodeDataUrl(url);
  if (!decoded) throw new Error(`${url} did not decode`);

  return {type: decoded.type, text: utf8Decode(decoded.bytes)};
}

describe("Headers", () => {
  test("names are case-insensitive", () => {
    const headers = new CrHeaders({"Content-Type": "text/plain"});

    expect(headers.get("content-type")).toBe("text/plain");
    expect(headers.has("CONTENT-TYPE")).toBe(true);
  });

  test("a missing header reads as null", () => {
    expect(new CrHeaders().get("missing")).toBeNull();
  });

  test("append combines values of the same name", () => {
    const headers = new CrHeaders();

    headers.append("X-A", "1");
    headers.append("x-a", "2");

    expect(headers.get("X-A")).toBe("1, 2");
  });

  test("set replaces every value of the name", () => {
    const headers = new CrHeaders([
      ["x-a", "1"],
      ["x-a", "2"],
    ]);

    headers.set("x-a", "3");

    expect(headers.get("x-a")).toBe("3");
  });

  test("delete removes the name in any case", () => {
    const headers = new CrHeaders({"Content-Type": "text/plain"});

    headers.delete("content-type");

    expect(headers.has("Content-Type")).toBe(false);
  });

  test("iterates sorted lower-case names and keeps set-cookie values apart", () => {
    const headers = new CrHeaders([
      ["Zeta", "z"],
      ["Set-Cookie", "a=1"],
      ["alpha", "a"],
      ["set-cookie", "b=2"],
      ["Alpha", "b"],
    ]);

    expect([...headers]).toEqual([
      ["alpha", "a, b"],
      ["set-cookie", "a=1"],
      ["set-cookie", "b=2"],
      ["zeta", "z"],
    ]);
    expect([...headers.keys()]).toEqual(["alpha", "set-cookie", "set-cookie", "zeta"]);
  });

  test("getSetCookie lists each cookie while get combines them", () => {
    const headers = new CrHeaders([
      ["Set-Cookie", "a=1"],
      ["set-cookie", "b=2"],
    ]);

    expect(headers.getSetCookie()).toEqual(["a=1", "b=2"]);
    expect(headers.get("set-cookie")).toBe("a=1, b=2");
  });

  test("forEach visits values in iteration order", () => {
    const headers = new CrHeaders([
      ["b", "2"],
      ["a", "1"],
    ]);
    const seen: string[] = [];

    headers.forEach((value, name) => {
      seen.push(`${name}:${value}`);
    });

    expect(seen).toEqual(["a:1", "b:2"]);
  });

  test("matches bun's Headers iteration", () => {
    const init: [string, string][] = [
      ["B", "2"],
      ["a", "1"],
      ["b", "3"],
    ];

    expect([...new CrHeaders(init)]).toEqual([...new Headers(init)] as [string, string][]);
  });

  test("copies another Headers and trims values", () => {
    expect(new CrHeaders(new CrHeaders({a: "  spaced \t"})).get("a")).toBe("spaced");
  });

  test.each([
    ["a name with a space", {"bad name": "x"}],
    ["a value with a newline", {a: "x\ny"}],
    ["a value outside Latin-1", {a: "Ā"}],
    ["a pair without a value", [["a"]]],
    ["null", null],
  ])("rejects %s", (_label, init) => {
    expect(() => new CrHeaders(init as never)).toThrow(TypeError);
  });

  test("response headers from Response.error are immutable", () => {
    expect(() => CrResponse.error().headers.set("a", "b")).toThrow(TypeError);
  });
});

describe("body extraction", () => {
  test.each([
    ["a string", "hi", "text/plain;charset=UTF-8"],
    ["URLSearchParams", new CrURLSearchParams("a=1&b=2"), "application/x-www-form-urlencoded;charset=UTF-8"],
    ["a typed Blob", new CrBlob(["x"], {type: "image/png"}), "image/png"],
    ["an untyped Blob", new CrBlob(["x"]), null],
    ["an ArrayBuffer", new Uint8Array([1, 2]).buffer, null],
  ])("%s gets its content type", (_label, body, type) => {
    expect(extractBody(body)?.type).toBe(type);
  });

  test("FormData gets a multipart content type with a boundary", () => {
    const form = new CrFormData();
    form.append("a", "1");

    expect(extractBody(form)?.type).toMatch(/^multipart\/form-data; boundary=/);
  });

  test("a typed array view is read as its bytes", () => {
    expect([...(extractBody(new Uint16Array([0x0201]))?.bytes ?? [])]).toEqual([1, 2]);
  });

  test.each([null, undefined])("%p has no body", (body) => {
    expect(extractBody(body)).toBeNull();
  });
});

describe("data: URLs", () => {
  test("decodes percent-encoded data as US-ASCII text", () => {
    expect(decodedDataUrl("data:,Hello%2C%20World")).toEqual({type: "text/plain;charset=US-ASCII", text: "Hello, World"});
  });

  test("decodes base64 data, lowercases the type and drops the fragment", () => {
    expect(decodedDataUrl("data:Text/HTML;base64,PGI+aGk8L2I+#frag")).toEqual({type: "text/html", text: "<b>hi</b>"});
  });

  test("a parameter without a type defaults to text/plain", () => {
    expect(decodeDataUrl("data:;charset=utf-8,x")?.type).toBe("text/plain;charset=utf-8");
  });

  test.each(["data:text/plain", "data:;base64,@@@"])("%s does not decode", (url) => {
    expect(decodeDataUrl(url)).toBeNull();
  });
});
