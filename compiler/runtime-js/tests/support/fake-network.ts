import type {CrHttpRequestInit, CrHttpResult, CrWebSocketEvent} from "../../src/globals/platform-shim.js";
import type {FakeHttpCall, FakePlatform, FakePlatformOptions, FakeSocket} from "./fake-platform-types.js";

type FakeNetworkRecords = Pick<FakePlatform, "httpCalls" | "sockets" | "autoRespond" | "failNextConnect">;

type FakeNetwork = Pick<FakePlatform, "httpAvailable" | "httpFetch" | "httpCancel" | "webSocketAvailable" | "webSocketConnect" | "webSocketSend" | "webSocketClose">;

function later(fn: () => void): void {
  setTimeout(fn, 0);
}

function httpResult(result: Partial<CrHttpResult>): CrHttpResult {
  return {
    status: 200,
    statusText: "OK",
    url: "",
    headers: [],
    body: new ArrayBuffer(0),
    redirected: false,
    error: "",
    ...result,
  };
}

export function fakeNetwork(fake: FakeNetworkRecords, options: FakePlatformOptions): FakeNetwork {
  let nextId = 1;

  return {
    httpAvailable: () => options.http ?? true,
    httpFetch(request: CrHttpRequestInit, done: (result: CrHttpResult) => void): number {
      const call: FakeHttpCall = {
        id: nextId++,
        request,
        cancelled: false,
        respond(result: Partial<CrHttpResult>): void {
          later(() => {
            if (!call.cancelled) done(httpResult(result));
          });
        },
      };
      fake.httpCalls.push(call);
      if (fake.autoRespond) call.respond(fake.autoRespond(request));

      return call.id;
    },
    httpCancel(id: number): void {
      const call = fake.httpCalls.find((c) => c.id === id);
      if (call) call.cancelled = true;
    },
    webSocketAvailable: () => options.webSocket ?? true,
    webSocketConnect(url: string, protocols: string[], onEvent: (event: CrWebSocketEvent) => void): number {
      if (fake.failNextConnect) {
        fake.failNextConnect = false;

        return 0;
      }

      const socket: FakeSocket = {
        id: nextId++,
        url,
        protocols,
        sent: [],
        closed: null,
        emit(event: CrWebSocketEvent): void {
          later(() => onEvent(event));
        },
      };
      fake.sockets.push(socket);

      return socket.id;
    },
    webSocketSend(id: number, data: string | ArrayBuffer): boolean {
      const socket = fake.sockets.find((s) => s.id === id);
      if (!socket || socket.closed) return false;

      socket.sent.push(data);

      return true;
    },
    webSocketClose(id: number, code: number, reason: string): void {
      const socket = fake.sockets.find((s) => s.id === id);
      if (socket) socket.closed = {code, reason};
    },
  };
}
