import type {FakeHttpCall, FakePlatform, FakeSocket} from "./fake-platform-types.js";

export function lastSocket(fake: FakePlatform): FakeSocket {
  const socket = fake.sockets.at(-1);
  if (!socket) throw new Error("no WebSocket was opened");

  return socket;
}

export function lastHttpCall(fake: FakePlatform): FakeHttpCall {
  const call = fake.httpCalls.at(-1);
  if (!call) throw new Error("no HTTP request was made");

  return call;
}
