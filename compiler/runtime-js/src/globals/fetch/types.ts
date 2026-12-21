import type {CrAbortSignal} from "../abort-signal.js";
import type {CrBlob} from "../blob.js";
import type {CrFormData} from "../form-data.js";
import type {CrURLSearchParams} from "../url/search-params.js";
import type {CrHeaders} from "./headers.js";
import type {CrRequestEnumValue} from "./request-init.js";

export type CrHeadersInit = CrHeaders | Iterable<Iterable<string>> | Record<string, string>;

export type CrBodyInit = string | ArrayBuffer | ArrayBufferView | CrBlob | CrFormData | CrURLSearchParams | null;

export interface BodyState {
  readonly bytes: Uint8Array | null;
  used: boolean;
  stream: object | null;
  readonly headers: CrHeaders;
}

export interface CrRequestInit {
  readonly method?: string;
  readonly headers?: CrHeadersInit;
  readonly body?: CrBodyInit;
  readonly signal?: CrAbortSignal | null;
  readonly redirect?: string;
  readonly credentials?: string;
  readonly mode?: string;
  readonly cache?: string;
  readonly referrer?: string;
  readonly referrerPolicy?: string;
  readonly integrity?: string;
  readonly keepalive?: boolean;
  readonly priority?: string;
  readonly duplex?: string;
  readonly window?: null;
}

export interface RequestState {
  readonly method: string;
  readonly url: string;
  readonly headers: CrHeaders;
  readonly signal: CrAbortSignal;
  readonly redirect: CrRequestEnumValue<"RequestRedirect">;
  readonly credentials: CrRequestEnumValue<"RequestCredentials">;
  readonly mode: CrRequestEnumValue<"RequestMode">;
  readonly cache: CrRequestEnumValue<"RequestCache">;
  readonly referrer: string;
  readonly referrerPolicy: CrRequestEnumValue<"ReferrerPolicy">;
  readonly integrity: string;
  readonly keepalive: boolean;
}

export type CrResponseType = "basic" | "cors" | "default" | "error" | "opaque" | "opaqueredirect";

export interface CrResponseInit {
  readonly status?: number;
  readonly statusText?: string;
  readonly headers?: CrHeadersInit;
}

export interface ResponseState {
  readonly type: CrResponseType;
  readonly url: string;
  readonly redirected: boolean;
  readonly status: number;
  readonly statusText: string;
  readonly headers: CrHeaders;
}
