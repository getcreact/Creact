import type {CrEvent} from "../../src/globals/event.js";
import {CrWebSocket} from "../../src/globals/websocket.js";
import {CrCloseEvent, CrMessageEvent} from "../../src/globals/websocket/events.js";
import {flush} from "./fake-platform.js";
import type {FakePlatform} from "./fake-platform-types.js";
import {lastSocket} from "./fake-platform-records.js";

function describeEvent(type: string, event: CrEvent): string {
  if (event instanceof CrCloseEvent) return `close:${event.code}:${event.reason}:${event.wasClean}`;
  if (event instanceof CrMessageEvent) return `message:${String(event.data)}`;

  return type;
}

export function recordSocketEvents(ws: CrWebSocket): string[] {
  const log: string[] = [];
  for (const type of ["open", "message", "error", "close"]) {
    ws.addEventListener(type, (event: CrEvent) => log.push(describeEvent(type, event)));
  }

  return log;
}

export async function openSocket(fake: FakePlatform, url = "wss://ws.test/chat"): Promise<CrWebSocket> {
  const ws = new CrWebSocket(url);
  lastSocket(fake).emit({type: "open", protocol: "", extensions: ""});
  await flush();

  return ws;
}
