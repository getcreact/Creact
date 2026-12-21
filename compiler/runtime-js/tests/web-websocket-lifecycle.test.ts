import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {CrBlob} from "../src/globals/blob.js";
import {utf8Decode} from "../src/globals/encoding/decoders.js";
import {CrWebSocket} from "../src/globals/websocket.js";
import {flush, installFakePlatform, uninstallFakePlatform} from "./support/fake-platform.js";
import type {FakePlatform} from "./support/fake-platform-types.js";
import {lastSocket} from "./support/fake-platform-records.js";
import {thrown} from "./support/thrown.js";
import {openSocket, recordSocketEvents} from "./support/websocket-session.js";

let fake: FakePlatform;

beforeEach(() => {
  fake = installFakePlatform();
});

afterEach(() => {
  uninstallFakePlatform();
});

describe("WebSocket opening", () => {
  test("starts CONNECTING", () => {
    expect(new CrWebSocket("ws://ws.test/").readyState).toBe(CrWebSocket.CONNECTING);
  });

  test("an open event moves it to OPEN with the negotiated protocol and extensions", async () => {
    const ws = new CrWebSocket("wss://ws.test/chat");

    lastSocket(fake).emit({type: "open", protocol: "chat", extensions: "permessage-deflate"});
    await flush();

    expect([ws.readyState, ws.protocol, ws.extensions]).toEqual([CrWebSocket.OPEN, "chat", "permessage-deflate"]);
  });

  test("onmessage receives the data and the origin", async () => {
    const ws = await openSocket(fake);
    let handled = "";
    ws.onmessage = (event) => {
      handled = `${String(event.data)}@${event.origin}`;
    };

    lastSocket(fake).emit({type: "message", data: "hello"});
    await flush();

    expect(handled).toBe("hello@wss://ws.test");
  });

  test("onopen and onclose handlers fire for their events", async () => {
    const ws = new CrWebSocket("ws://ws.test/");
    const calls: string[] = [];
    ws.onopen = () => calls.push("open");
    ws.onclose = (event) => calls.push(`close ${event.code}`);
    ws.onerror = () => calls.push("error");
    const socket = lastSocket(fake);

    socket.emit({type: "open", protocol: "", extensions: ""});
    socket.emit({type: "close", code: 1001, reason: "", wasClean: true});
    await flush();

    expect(calls).toEqual(["open", "close 1001"]);
  });

  test("a connect that fails at once stays CONNECTING until the next task", () => {
    fake.failNextConnect = true;
    const ws = new CrWebSocket("ws://ws.test/");
    const log = recordSocketEvents(ws);

    expect([ws.readyState, log]).toEqual([CrWebSocket.CONNECTING, []]);
  });

  test("a connect that fails at once then fires error and close 1006", async () => {
    fake.failNextConnect = true;
    const ws = new CrWebSocket("ws://ws.test/");
    const log = recordSocketEvents(ws);

    await flush();

    expect(ws.readyState).toBe(CrWebSocket.CLOSED);
    expect(log).toEqual(["error", "close:1006::false"]);
  });
});

describe("WebSocket messages", () => {
  test("binary messages arrive as a Blob by default", async () => {
    const ws = await openSocket(fake);
    const received: unknown[] = [];
    ws.onmessage = (event) => received.push(event.data);

    lastSocket(fake).emit({type: "message", data: new Uint8Array([1, 2]).buffer});
    await flush();

    const [blob] = received;
    expect(blob).toBeInstanceOf(CrBlob);
    expect([...(await (blob as CrBlob).bytes())]).toEqual([1, 2]);
  });

  test("binary messages arrive as an ArrayBuffer with binaryType arraybuffer", async () => {
    const ws = await openSocket(fake);
    const received: unknown[] = [];
    ws.onmessage = (event) => received.push(event.data);
    ws.binaryType = "arraybuffer";

    lastSocket(fake).emit({type: "message", data: new Uint8Array([3]).buffer});
    await flush();

    expect(received[0]).toBeInstanceOf(ArrayBuffer);
  });

  test("an unknown binaryType is ignored", async () => {
    const ws = await openSocket(fake);
    ws.binaryType = "arraybuffer";

    (ws as unknown as {binaryType: string}).binaryType = "bogus";

    expect(ws.binaryType).toBe("arraybuffer");
  });
});

describe("WebSocket send", () => {
  test("send while connecting throws InvalidStateError", () => {
    const ws = new CrWebSocket("ws://ws.test/");

    expect(thrown(() => ws.send("x")).name).toBe("InvalidStateError");
  });

  test("send passes strings, buffers, views and blobs to the sink", async () => {
    const ws = await openSocket(fake);

    ws.send("text");
    ws.send(new Uint8Array([1, 2]).buffer);
    ws.send(new Uint8Array([9, 3, 4, 9]).subarray(1, 3));
    ws.send(new CrBlob(["blob"]));

    const [text, buffer, view, blob] = lastSocket(fake).sent;
    expect(text).toBe("text");
    expect([...new Uint8Array(buffer as ArrayBuffer)]).toEqual([1, 2]);
    expect([...new Uint8Array(view as ArrayBuffer)]).toEqual([3, 4]);
    expect(utf8Decode(new Uint8Array(blob as ArrayBuffer))).toBe("blob");
    expect(ws.bufferedAmount).toBe(0);
  });

  test("send after close grows bufferedAmount by the UTF-8 length and sends nothing", async () => {
    const ws = await openSocket(fake);
    ws.close();

    ws.send("héllo");

    expect(ws.bufferedAmount).toBe(6);
    expect(lastSocket(fake).sent).toEqual([]);
  });
});
