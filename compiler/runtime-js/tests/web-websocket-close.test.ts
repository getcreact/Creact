import {afterEach, beforeEach, describe, expect, test} from "bun:test";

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

describe("WebSocket close", () => {
  test("close moves to CLOSING and asks the sink to close", async () => {
    const ws = await openSocket(fake);

    ws.close(1000, "bye");

    expect(ws.readyState).toBe(CrWebSocket.CLOSING);
    expect(lastSocket(fake).closed).toEqual({code: 1000, reason: "bye"});
  });

  test("a clean close drops messages that arrive while closing", async () => {
    const ws = await openSocket(fake);
    const log = recordSocketEvents(ws);
    const socket = lastSocket(fake);
    ws.close(1000, "bye");

    socket.emit({type: "message", data: "late"});
    socket.emit({type: "close", code: 1000, reason: "bye", wasClean: true});
    await flush();

    expect(ws.readyState).toBe(CrWebSocket.CLOSED);
    expect(log).toEqual(["close:1000:bye:true"]);
  });

  test("an unclean close fires error then close", async () => {
    const log = recordSocketEvents(new CrWebSocket("ws://ws.test/"));

    lastSocket(fake).emit({type: "close", code: 1006, reason: "", wasClean: false});
    await flush();

    expect(log).toEqual(["error", "close:1006::false"]);
  });

  test.each([1001, 5000])("close with code %i throws InvalidAccessError and stays open", async (code) => {
    const ws = await openSocket(fake);

    expect(thrown(() => ws.close(code)).name).toBe("InvalidAccessError");
    expect(ws.readyState).toBe(CrWebSocket.OPEN);
  });

  test("a reason over 123 bytes throws a SyntaxError", async () => {
    const ws = await openSocket(fake);

    expect(thrown(() => ws.close(1000, "x".repeat(124))).name).toBe("SyntaxError");
  });

  test("an application code with a 123 byte reason is sent to the sink", async () => {
    const ws = await openSocket(fake);

    ws.close(4000, "x".repeat(123));

    expect(lastSocket(fake).closed).toEqual({code: 4000, reason: "x".repeat(123)});
  });

  test("a second close does not replace the first", async () => {
    const ws = await openSocket(fake);
    ws.close(4000);

    ws.close();

    expect(lastSocket(fake).closed?.code).toBe(4000);
  });

  test("close while connecting fails the connection through the sink", async () => {
    const ws = new CrWebSocket("ws://ws.test/");
    const log = recordSocketEvents(ws);
    const socket = lastSocket(fake);

    ws.close();
    expect(ws.readyState).toBe(CrWebSocket.CLOSING);
    socket.emit({type: "open", protocol: "", extensions: ""});
    socket.emit({type: "close", code: 1006, reason: "", wasClean: false});
    await flush();

    expect(log).toEqual(["error", "close:1006::false"]);
  });
});
