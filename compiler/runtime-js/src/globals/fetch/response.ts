import {utf8Encode} from "../encoding/utf8.js";
import type {CrURL} from "../url.js";
import {constructing, executing} from "../webidl/args.js";
import {internalSlot} from "../webidl/brand.js";
import {defineTag} from "../webidl/define.js";
import {bodyOf, CrBody, extractBody, setBody} from "./body.js";
import {CrHeaders, cloneHeaders, headersFromPairs} from "./headers.js";
import resolveUrl from "./resolve-url.js";
import type {CrBodyInit, CrResponseInit, CrResponseType, ResponseState} from "./types.js";

const responseStates = new WeakMap<object, ResponseState>();

function responseStateOf(response: unknown): ResponseState {
  return internalSlot(responseStates, response, "a Response");
}

export const NULL_BODY_STATUSES: ReadonlySet<number> = new Set([101, 103, 204, 205, 304]);

export const REDIRECT_STATUSES: ReadonlySet<number> = new Set([301, 302, 303, 307, 308]);

const REASON_PHRASE = /^[\t\x20-\x7e\x80-\xff]*$/;

export function makeResponse(state: ResponseState, bytes: Uint8Array | null): CrResponse {
  const response = Object.create(CrResponse.prototype) as CrResponse;
  responseStates.set(response, state);
  setBody(response, state.headers, bytes);

  return response;
}

export function emptyResponse(type: CrResponseType, status: number, headers: CrHeaders, url = ""): CrResponse {
  return makeResponse({type, url, redirected: false, status, statusText: "", headers}, null);
}

function unsignedShort(value: unknown): number {
  return Math.trunc(Number(value)) & 0xffff;
}

function responseStatus(value: unknown): number {
  const status = value === undefined ? 200 : unsignedShort(value);
  if (status < 200 || status > 599) {
    throw new RangeError(`${constructing("Response")}: The status provided (${status}) is outside the range [200, 599].`);
  }

  return status;
}

function responseStatusText(value: unknown): string {
  const statusText = value === undefined ? "" : String(value);
  if (!REASON_PHRASE.test(statusText)) {
    throw new TypeError(`${constructing("Response")}: Invalid statusText`);
  }

  return statusText;
}

export class CrResponse extends CrBody {
  constructor(body: CrBodyInit = null, init?: CrResponseInit | null) {
    super();
    const options: CrResponseInit = init ?? {};
    const status = responseStatus(options.status);
    const statusText = responseStatusText(options.statusText);
    const extracted = extractBody(body);
    if (extracted && NULL_BODY_STATUSES.has(status)) {
      throw new TypeError(`${constructing("Response")}: Response with null body status cannot have body`);
    }

    const headers = new CrHeaders(options.headers);
    responseStates.set(this, {type: "default", url: "", redirected: false, status, statusText, headers});
    setBody(this, headers, extracted?.bytes ?? null, extracted?.type);
  }

  static error(): CrResponse {
    return emptyResponse("error", 0, headersFromPairs([]));
  }

  static redirect(url: string | CrURL, status = 302): CrResponse {
    const target = resolveUrl(url).href;
    const code = unsignedShort(status);
    if (!REDIRECT_STATUSES.has(code)) {
      throw new RangeError(`${executing("redirect", "Response")}: Invalid status code ${code}`);
    }

    return emptyResponse("default", code, headersFromPairs(["location", target]));
  }

  static json(data: unknown, init?: CrResponseInit | null): CrResponse {
    const text = JSON.stringify(data);
    if (text === undefined) {
      throw new TypeError(`${executing("json", "Response")}: Value is not JSON serializable`);
    }

    const response = new CrResponse(null, init);
    if (NULL_BODY_STATUSES.has(response.status)) {
      throw new TypeError(`${executing("json", "Response")}: Response with null body status cannot have body`);
    }

    setBody(response, response.headers, utf8Encode(text), "application/json");

    return response;
  }

  get type(): CrResponseType {
    return responseStateOf(this).type;
  }

  get url(): string {
    return responseStateOf(this).url;
  }

  get redirected(): boolean {
    return responseStateOf(this).redirected;
  }

  get status(): number {
    return responseStateOf(this).status;
  }

  get ok(): boolean {
    const {status} = responseStateOf(this);

    return status >= 200 && status <= 299;
  }

  get statusText(): string {
    return responseStateOf(this).statusText;
  }

  get headers(): CrHeaders {
    return responseStateOf(this).headers;
  }

  clone(): CrResponse {
    const state = responseStateOf(this);
    const body = bodyOf(this);
    if (body.used) {
      throw new TypeError(`${executing("clone", "Response")}: Response body is already used`);
    }

    return makeResponse({...state, headers: cloneHeaders(state.headers)}, body.bytes);
  }
}

defineTag(CrResponse.prototype, "Response");
