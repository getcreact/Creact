export interface CrHttpRequestInit {
  readonly method: string;
  readonly url: string;
  readonly headers: string[];
  readonly body: ArrayBuffer | null;
  readonly redirect: "follow" | "error" | "manual";
  readonly timeoutMs: number;
}

export interface CrHttpResult {
  readonly status: number;
  readonly statusText: string;
  readonly url: string;
  readonly headers: string[];
  readonly body: ArrayBuffer;
  readonly redirected: boolean;
  readonly error: string;
}

export type CrWebSocketEvent =
  | {readonly type: "open"; readonly protocol: string; readonly extensions: string}
  | {readonly type: "message"; readonly data: string | ArrayBuffer}
  | {
      readonly type: "close";
      readonly code: number;
      readonly reason: string;
      readonly wasClean: boolean;
    };

export interface CrPlatformShim {
  getRandomValues(view: Uint8Array): void;
  storageLoad(): string | null;
  storageSave(json: string): void;
  storagePersistent(): boolean;
  openUrl(url: string): boolean;
  clipboardWriteText(text: string): boolean;
  clipboardReadText(done: (text: string | null) => void): boolean;
  httpAvailable(): boolean;
  httpFetch(request: CrHttpRequestInit, done: (result: CrHttpResult) => void): number;
  httpCancel(id: number): void;
  webSocketAvailable(): boolean;
  webSocketConnect(url: string, protocols: string[], onEvent: (event: CrWebSocketEvent) => void): number;
  webSocketSend(id: number, data: string | ArrayBuffer): boolean;
  webSocketClose(id: number, code: number, reason: string): void;
  hardwareConcurrency(): number;
  readonly version: string;
}

export interface CrPlatformLocale {
  readonly locale?: string;
  readonly languages?: string[];
  readonly timeZone?: string;
  readonly platform?: string;
}

export function platformShim(): CrPlatformShim | undefined {
  return (globalThis as {__cr_platform?: CrPlatformShim}).__cr_platform;
}

export function platformLocale(): CrPlatformLocale {
  const viewport = (globalThis as {__cr_viewport?: {conventions?: CrPlatformLocale}}).__cr_viewport;

  return viewport?.conventions ?? {};
}
