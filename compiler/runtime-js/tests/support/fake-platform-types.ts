import type {CrHttpRequestInit, CrHttpResult, CrPlatformLocale, CrPlatformShim, CrWebSocketEvent} from "../../src/globals/platform-shim.js";

export interface FakeSocket {
  id: number;
  url: string;
  protocols: string[];
  sent: (string | ArrayBuffer)[];
  closed: {code: number; reason: string} | null;
  emit(event: CrWebSocketEvent): void;
}

export interface FakeHttpCall {
  id: number;
  request: CrHttpRequestInit;
  cancelled: boolean;
  respond(result: Partial<CrHttpResult>): void;
}

export interface FakePlatformOptions {
  storage?: string | null;
  persistent?: boolean;
  clipboard?: boolean;
  http?: boolean;
  webSocket?: boolean;
  openUrl?: boolean;
  conventions?: CrPlatformLocale;
  viewport?: Record<string, unknown>;
}

export interface FakePlatform extends CrPlatformShim {
  saved: string[];
  opened: string[];
  clipboardText: string | null;
  httpCalls: FakeHttpCall[];
  sockets: FakeSocket[];
  autoRespond: ((request: CrHttpRequestInit) => Partial<CrHttpResult>) | null;
  failNextConnect: boolean;
}
