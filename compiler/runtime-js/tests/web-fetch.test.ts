import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {CrAbortController} from "../src/globals/abort-controller.js";
import {CrDOMException} from "../src/globals/dom-exception.js";
import {utf8Decode} from "../src/globals/encoding/decoders.js";
import {CrHeaders} from "../src/globals/fetch/headers.js";
import {CrRequest} from "../src/globals/fetch/request.js";
import {CrResponse} from "../src/globals/fetch/response.js";
import {crFetch, installFetch} from "../src/globals/fetch.js";
import {CrFormData} from "../src/globals/form-data.js";
import {flush, installFakePlatform, uninstallFakePlatform} from "./support/fake-platform.js";
import type {FakePlatform} from "./support/fake-platform-types.js";
import {lastHttpCall} from "./support/fake-platform-records.js";
import {bytesOf, requestBodyText, requestHeader} from "./support/fetch-sink.js";
import {rejection} from "./support/rejection.js";

let fake: FakePlatform;

beforeEach(() => {
  fake = installFakePlatform();
});

afterEach(() => {
  uninstallFakePlatform();
});

function postItem(): Promise<CrResponse> {
  return crFetch("https://api.test/items?x=1#frag", {method: "POST", body: "payload", headers: {"X-Token": "t"}});
}

async function createdResponse(): Promise<CrResponse> {
  const pending = postItem();
  lastHttpCall(fake).respond({
    status: 201,
    statusText: "Created",
    url: "https://api.test/items/1",
    headers: ["Content-Type", "application/json", "Set-Cookie", "a=1", "Set-Cookie", "b=2"],
    body: bytesOf('{"id":1}'),
    redirected: true,
  });

  return pending;
}

describe("fetch through the HTTP sink", () => {
  test("sends one request with the method, the URL without fragment and the defaults", () => {
    postItem();

    const call = lastHttpCall(fake);
    expect(fake.httpCalls).toHaveLength(1);
    expect([call.request.method, call.request.url, call.request.redirect, call.request.timeoutMs]).toEqual(["POST", "https://api.test/items?x=1", "follow", 0]);
  });

  test("sends the headers with the body content type and a default accept", () => {
    postItem();

    expect(lastHttpCall(fake).request.headers).toEqual(["x-token", "t", "content-type", "text/plain;charset=UTF-8", "accept", "*/*"]);
  });

  test("sends the body bytes", () => {
    postItem();

    expect(requestBodyText(lastHttpCall(fake))).toBe("payload");
  });

  test("builds a basic response from the sink result", async () => {
    const response = await createdResponse();

    expect(response).toBeInstanceOf(CrResponse);
    expect([response.status, response.statusText, response.ok, response.url, response.redirected, response.type]).toEqual([201, "Created", true, "https://api.test/items/1", true, "basic"]);
    expect(await response.json()).toEqual({id: 1});
  });

  test("response headers keep set-cookie values apart and are immutable", async () => {
    const response = await createdResponse();

    expect(response.headers.getSetCookie()).toEqual(["a=1", "b=2"]);
    expect(() => response.headers.set("a", "b")).toThrow(TypeError);
  });

  test("a response header with non-Latin-1 text is kept as its UTF-8 bytes, like a browser", async () => {
    const pending = crFetch("https://api.test/file");
    lastHttpCall(fake).respond({headers: ["Content-Disposition", 'attachment; filename="日本語.pdf"', "X-Plain", "café"]});
    const response = await pending;

    const disposition = response.headers.get("content-disposition") ?? "";
    expect(disposition).toBe('attachment; filename="æ¥æ¬èª.pdf"');
    expect(utf8Decode(Uint8Array.from(disposition, (char) => char.charCodeAt(0)))).toBe('attachment; filename="日本語.pdf"');
    expect(response.headers.get("x-plain")).toBe("café");
  });

  test("the response URL defaults to the request URL", async () => {
    fake.autoRespond = () => ({body: bytesOf("ok")});

    const response = await crFetch(new CrRequest("https://api.test/a#x"));

    expect(response.url).toBe("https://api.test/a");
    expect(await response.text()).toBe("ok");
  });

  test("a null-body status drops the body", async () => {
    fake.autoRespond = () => ({status: 204, body: bytesOf("ignored")});

    expect(await (await crFetch("https://api.test/")).text()).toBe("");
  });

  test("status 0 rejects with Failed to fetch and the sink error", async () => {
    fake.autoRespond = () => ({status: 0, error: "connection refused"});

    const error = await rejection(crFetch("https://api.test/"));

    expect(error).toBeInstanceOf(TypeError);
    expect(error).toMatchObject({message: "Failed to fetch: connection refused"});
  });

  test("FormData is sent as multipart", async () => {
    const form = new CrFormData();
    form.append("a", "1");
    fake.autoRespond = () => ({});

    await crFetch("https://api.test/", {method: "POST", body: form});

    const call = lastHttpCall(fake);
    expect(requestHeader(call, "content-type")).toMatch(/^multipart\/form-data; boundary=/);
    expect(requestBodyText(call)).toContain('name="a"\r\n\r\n1\r\n');
  });
});

describe("fetch redirects", () => {
  test("redirect error rejects a redirected response", async () => {
    fake.autoRespond = () => ({status: 200, redirected: true});

    expect(await rejection(crFetch("https://api.test/", {redirect: "error"}))).toBeInstanceOf(TypeError);
  });

  test("redirect manual is passed to the sink and gives an opaque redirect", async () => {
    fake.autoRespond = () => ({status: 302, headers: ["Location", "/next"]});

    const response = await crFetch("https://api.test/", {redirect: "manual"});

    expect(lastHttpCall(fake).request.redirect).toBe("manual");
    expect([response.type, response.status, [...response.headers]]).toEqual(["opaqueredirect", 0, []]);
  });
});

describe("fetch abort", () => {
  test("abort cancels the request and rejects with an AbortError", async () => {
    const controller = new CrAbortController();
    const pending = crFetch("https://api.test/", {signal: controller.signal});

    controller.abort();

    const error = await rejection(pending);
    expect(error).toBeInstanceOf(CrDOMException);
    expect(error).toMatchObject({name: "AbortError"});
    expect(lastHttpCall(fake).cancelled).toBe(true);
  });

  test("a late answer to an aborted request is dropped", async () => {
    const controller = new CrAbortController();
    const settled: string[] = [];
    crFetch("https://api.test/", {signal: controller.signal}).then(
      () => settled.push("resolved"),
      () => settled.push("rejected"),
    );
    controller.abort();

    lastHttpCall(fake).respond({status: 200});
    await flush();

    expect(settled).toEqual(["rejected"]);
  });

  test("an already-aborted signal rejects with its reason without calling the sink", async () => {
    const controller = new CrAbortController();
    controller.abort("stop");

    expect(await rejection(crFetch("https://api.test/", {signal: controller.signal}))).toBe("stop");
    expect(fake.httpCalls).toHaveLength(0);
  });

  test("abort after the response leaves the body readable", async () => {
    const controller = new CrAbortController();
    fake.autoRespond = () => ({body: bytesOf("done")});
    const response = await crFetch("https://api.test/", {signal: controller.signal});

    controller.abort();

    expect(await response.text()).toBe("done");
    expect(lastHttpCall(fake).cancelled).toBe(false);
  });
});

describe("installFetch", () => {
  test("installs fetch, Headers, Request, Response and FormData when missing", () => {
    const scope: Record<string, unknown> = {};

    installFetch(scope);

    expect(scope).toEqual({fetch: crFetch, Headers: CrHeaders, Request: CrRequest, Response: CrResponse, FormData: CrFormData});
  });

  test("keeps existing globals", () => {
    const native = {fetch, Headers, Request, Response, FormData};
    const scope: Record<string, unknown> = {...native};

    installFetch(scope);

    expect(scope).toEqual(native);
  });
});
