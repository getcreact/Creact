import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {CrDOMException} from "../src/globals/dom-exception.js";
import {CrWebSocket, installWebSocket} from "../src/globals/websocket.js";
import {CrCloseEvent, CrMessageEvent} from "../src/globals/websocket/events.js";
import {installFakePlatform, uninstallFakePlatform} from "./support/fake-platform.js";
import type {FakePlatform} from "./support/fake-platform-types.js";
import {lastSocket} from "./support/fake-platform-records.js";
import {thrown} from "./support/thrown.js";

describe("WebSocket construction", () => {
  let fake: FakePlatform;

  beforeEach(() => {
    fake = installFakePlatform();
  });

  afterEach(() => {
    uninstallFakePlatform();
  });

  test("ready state constants are 0 to 3 on the class", () => {
    expect([CrWebSocket.CONNECTING, CrWebSocket.OPEN, CrWebSocket.CLOSING, CrWebSocket.CLOSED]).toEqual([0, 1, 2, 3]);
  });

  test("ready state constants are 0 to 3 on instances", () => {
    const ws = new CrWebSocket("ws://ws.test/");

    expect([ws.CONNECTING, ws.OPEN, ws.CLOSING, ws.CLOSED]).toEqual([0, 1, 2, 3]);
  });

  test("toString tags it as a WebSocket", () => {
    expect(Object.prototype.toString.call(new CrWebSocket("ws://ws.test/"))).toBe("[object WebSocket]");
  });

  test.each([
    ["https://ws.test/a?b=1", "wss://ws.test/a?b=1"],
    ["http://ws.test", "ws://ws.test/"],
  ])("maps %s to %s", (input, url) => {
    expect(new CrWebSocket(input).url).toBe(url);
  });

  test("opens the sink with the mapped URL", () => {
    new CrWebSocket("http://ws.test");

    expect(lastSocket(fake).url).toBe("ws://ws.test/");
  });

  test.each(["ftp://ws.test/", "ws://ws.test/#x", "ws://ws.test/#", "not a url"])("rejects the URL %p with a SyntaxError", (url) => {
    expect(thrown(() => new CrWebSocket(url)).name).toBe("SyntaxError");
  });

  test("a single protocol string is passed as a list", () => {
    new CrWebSocket("ws://ws.test/", "chat");

    expect(lastSocket(fake).protocols).toEqual(["chat"]);
  });

  test("a protocol list is passed as is", () => {
    new CrWebSocket("ws://ws.test/", ["a", "b"]);

    expect(lastSocket(fake).protocols).toEqual(["a", "b"]);
  });

  test.each([
    ["duplicate", ["a", "a"]],
    ["invalid", "bad proto"],
    ["empty", [""]],
  ])("%s protocols throw a SyntaxError", (_label, protocols) => {
    expect(thrown(() => new CrWebSocket("ws://ws.test/", protocols)).name).toBe("SyntaxError");
  });

  test("throws NotSupportedError without a WebSocket sink", () => {
    installFakePlatform({webSocket: false});

    const error = thrown(() => new CrWebSocket("ws://ws.test/"));

    expect(error).toBeInstanceOf(CrDOMException);
    expect(error.name).toBe("NotSupportedError");
    expect(error.message).toBe("WebSocket is not available: the host installed no WebSocket sink (creact_host_set_websocket)");
  });
});

describe("WebSocket event classes", () => {
  test("MessageEvent carries its fields with defaults", () => {
    const event = new CrMessageEvent("message", {data: 1, origin: "ws://x"});

    expect([event.data, event.origin, event.lastEventId, event.source]).toEqual([1, "ws://x", "", null]);
  });

  test("CloseEvent carries its fields", () => {
    const event = new CrCloseEvent("close", {code: 1000, reason: "r", wasClean: true});

    expect([event.code, event.reason, event.wasClean]).toEqual([1000, "r", true]);
  });

  test("CloseEvent code defaults to 0", () => {
    expect(new CrCloseEvent("close").code).toBe(0);
  });
});

describe("installWebSocket", () => {
  test("installs WebSocket, MessageEvent and CloseEvent when missing", () => {
    const scope: Record<string, unknown> = {};

    installWebSocket(scope);

    expect([scope.WebSocket, scope.MessageEvent, scope.CloseEvent]).toEqual([CrWebSocket, CrMessageEvent, CrCloseEvent]);
  });

  test("keeps an existing WebSocket", () => {
    const scope: Record<string, unknown> = {WebSocket, MessageEvent, CloseEvent};

    installWebSocket(scope);

    expect(scope.WebSocket).toBe(WebSocket);
  });
});

describe("WebSocket events", () => {
  test("MessageEvent and CloseEvent require a type", () => {
    // @ts-expect-error the type argument is required
    expect(thrown(() => new CrMessageEvent()).message).toContain("Failed to construct 'MessageEvent'");
    // @ts-expect-error the type argument is required
    expect(thrown(() => new CrCloseEvent()).message).toContain("Failed to construct 'CloseEvent'");
  });
});
