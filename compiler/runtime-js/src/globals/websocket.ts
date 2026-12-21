import {type CrBlob, blobFromBytes} from "./blob.js";
import {CrDOMException} from "./dom-exception.js";
import {CrEvent} from "./event.js";
import defineEventHandler from "./event-handler.js";
import {CrEventTarget} from "./event-target.js";
import {type CrWebSocketEvent, platformShim} from "./platform-shim.js";
import type {CrURL} from "./url.js";
import {constructing, executing, requireArgs} from "./webidl/args.js";
import {internalSlot} from "./webidl/brand.js";
import {defineConstants, defineTag, installMissing} from "./webidl/define.js";
import {closeCode, closeReason, sendPayload, socketProtocols, socketUrl} from "./websocket/arguments.js";
import {CrCloseEvent, CrMessageEvent} from "./websocket/events.js";

enum ReadyState {
  Connecting = 0,
  Open = 1,
  Closing = 2,
  Closed = 3,
}

const ABNORMAL_CLOSURE = 1006;

type CrBinaryType = "blob" | "arraybuffer";

interface SocketState {
  id: number;
  readonly url: string;
  readonly origin: string;
  readyState: ReadyState;
  protocol: string;
  extensions: string;
  binaryType: CrBinaryType;
  bufferedAmount: number;
}

const sockets = new WeakMap<object, SocketState>();

function socketOf(socket: unknown): SocketState {
  return internalSlot(sockets, socket, "a WebSocket");
}

function defer(callback: () => void): void {
  const globals = globalThis as {setTimeout?: (callback: () => void, delay: number) => unknown};
  if (typeof globals.setTimeout === "function") globals.setTimeout(callback, 0);
  else Promise.resolve().then(callback);
}

function messageData(state: SocketState, data: string | ArrayBuffer): string | ArrayBuffer | CrBlob {
  if (typeof data === "string" || state.binaryType === "arraybuffer") return data;

  return blobFromBytes(new Uint8Array(data));
}

export class CrWebSocket extends CrEventTarget {
  static readonly CONNECTING = ReadyState.Connecting;
  static readonly OPEN = ReadyState.Open;
  static readonly CLOSING = ReadyState.Closing;
  static readonly CLOSED = ReadyState.Closed;

  declare readonly CONNECTING: ReadyState.Connecting;
  declare readonly OPEN: ReadyState.Open;
  declare readonly CLOSING: ReadyState.Closing;
  declare readonly CLOSED: ReadyState.Closed;

  declare onopen: ((event: CrEvent) => unknown) | null;
  declare onmessage: ((event: CrMessageEvent) => unknown) | null;
  declare onerror: ((event: CrEvent) => unknown) | null;
  declare onclose: ((event: CrCloseEvent) => unknown) | null;

  constructor(...args: [url: string | CrURL, protocols?: string | string[]]) {
    const [url, protocols] = args;
    requireArgs(constructing("WebSocket"), args.length);

    const shim = platformShim();
    if (!shim?.webSocketAvailable()) {
      throw new CrDOMException("WebSocket is not available: the host installed no WebSocket sink (creact_host_set_websocket)", "NotSupportedError");
    }

    super();
    const parsed = socketUrl(url);
    const list = socketProtocols(protocols);
    const state: SocketState = {
      id: 0,
      url: parsed.href,
      origin: parsed.origin,
      readyState: ReadyState.Connecting,
      protocol: "",
      extensions: "",
      binaryType: "blob",
      bufferedAmount: 0,
    };
    sockets.set(this, state);
    state.id = shim.webSocketConnect(state.url, list, (event) => this.onSinkEvent(state, event));
    if (state.id === 0) defer(() => this.finish(state, ABNORMAL_CLOSURE, "", false));
  }

  get url(): string {
    return socketOf(this).url;
  }

  get readyState(): number {
    return socketOf(this).readyState;
  }

  get bufferedAmount(): number {
    return socketOf(this).bufferedAmount;
  }

  get protocol(): string {
    return socketOf(this).protocol;
  }

  get extensions(): string {
    return socketOf(this).extensions;
  }

  get binaryType(): CrBinaryType {
    return socketOf(this).binaryType;
  }

  set binaryType(value: CrBinaryType) {
    if (value === "blob" || value === "arraybuffer") socketOf(this).binaryType = value;
  }

  send(...args: [data: string | ArrayBuffer | ArrayBufferView | CrBlob]): void {
    const [data] = args;
    requireArgs(executing("send", "WebSocket"), args.length);

    const state = socketOf(this);
    if (state.readyState === ReadyState.Connecting) {
      throw new CrDOMException(`${executing("send", "WebSocket")}: Still in CONNECTING state.`, "InvalidStateError");
    }

    const {payload, size} = sendPayload(data);
    if (state.readyState !== ReadyState.Open) {
      state.bufferedAmount += size;

      return;
    }

    platformShim()?.webSocketSend(state.id, payload);
  }

  close(code?: number, reason?: string): void {
    const state = socketOf(this);
    const validCode = closeCode(code);
    const validReason = closeReason(reason);
    if (state.readyState === ReadyState.Closing || state.readyState === ReadyState.Closed) return;

    state.readyState = ReadyState.Closing;
    if (state.id !== 0) platformShim()?.webSocketClose(state.id, validCode, validReason);
  }

  private onSinkEvent(state: SocketState, event: CrWebSocketEvent): void {
    if (event.type === "open") this.onOpen(state, event.protocol, event.extensions);
    else if (event.type === "message") this.onMessage(state, event.data);
    else this.finish(state, event.code, event.reason, event.wasClean);
  }

  private onOpen(state: SocketState, protocol: string, extensions: string): void {
    if (state.readyState !== ReadyState.Connecting) return;

    state.readyState = ReadyState.Open;
    state.protocol = protocol;
    state.extensions = extensions;
    this.dispatchEvent(new CrEvent("open"));
  }

  private onMessage(state: SocketState, data: string | ArrayBuffer): void {
    if (state.readyState !== ReadyState.Open) return;

    this.dispatchEvent(new CrMessageEvent("message", {data: messageData(state, data), origin: state.origin}));
  }

  private finish(state: SocketState, code: number, reason: string, wasClean: boolean): void {
    if (state.readyState === ReadyState.Closed) return;

    state.readyState = ReadyState.Closed;
    if (!wasClean) this.dispatchEvent(new CrEvent("error"));
    this.dispatchEvent(new CrCloseEvent("close", {code, reason, wasClean}));
  }
}

defineTag(CrWebSocket.prototype, "WebSocket");
defineConstants(CrWebSocket.prototype, {
  CONNECTING: ReadyState.Connecting,
  OPEN: ReadyState.Open,
  CLOSING: ReadyState.Closing,
  CLOSED: ReadyState.Closed,
});

for (const type of ["open", "message", "error", "close"]) defineEventHandler(CrWebSocket.prototype, type);

export function installWebSocket(globals: object): void {
  installMissing(globals, {WebSocket: CrWebSocket, MessageEvent: CrMessageEvent, CloseEvent: CrCloseEvent});
}
