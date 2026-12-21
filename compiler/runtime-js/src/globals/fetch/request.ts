import {CrAbortSignal} from "../abort-signal.js";
import type {CrURL} from "../url.js";
import {constructing, executing, requireArgs} from "../webidl/args.js";
import {internalSlot} from "../webidl/brand.js";
import {defineTag} from "../webidl/define.js";
import {bodyOf, CrBody, extractBody, setBody} from "./body.js";
import {CrHeaders, cloneHeaders} from "./headers.js";
import {checkRequestBody, invalidRequest, requestEnum, requestMethod, requestReferrer, requestSignal, requestUrl} from "./request-init.js";
import type {BodyState, CrRequestInit, RequestState} from "./types.js";

const requestStates = new WeakMap<object, RequestState>();

export function requestStateOf(request: unknown): RequestState {
  return internalSlot(requestStates, request, "a Request");
}

function requestHeaders(init: CrRequestInit, from: RequestState | undefined): CrHeaders {
  if (init.headers !== undefined) return new CrHeaders(init.headers);

  return from ? cloneHeaders(from.headers) : new CrHeaders();
}

function requestMode(init: CrRequestInit, from: RequestState | undefined): RequestState["mode"] {
  const mode = requestEnum("RequestMode", init.mode, from?.mode ?? "cors");
  if (mode === "navigate") {
    throw invalidRequest("Cannot construct a Request with a RequestInit whose mode member is set as 'navigate'.");
  }

  return mode;
}

function inheritBody(request: CrRequest, headers: CrHeaders, inherited: BodyState | null): void {
  setBody(request, headers, inherited?.bytes ?? null);
  if (inherited?.bytes) inherited.used = true;
}

export class CrRequest extends CrBody {
  constructor(...args: [input: string | CrURL | CrRequest, init?: CrRequestInit | null]) {
    const [input, init] = args;
    requireArgs(constructing("Request"), args.length);
    super();
    const options: CrRequestInit = init ?? {};
    const from = requestStates.get(input as object);
    const inheritedBody = from ? bodyOf(input) : null;
    const method = options.method !== undefined ? requestMethod(options.method) : (from?.method ?? "GET");
    const mode = requestMode(options, from);
    checkRequestBody(method, options.body !== undefined && options.body !== null, inheritedBody);
    const signal = requestSignal(options.signal, from?.signal ?? null);
    const headers = requestHeaders(options, from);
    requestStates.set(this, {
      method,
      url: from ? from.url : requestUrl(input),
      headers,
      signal: CrAbortSignal.any(signal ? [signal] : []),
      redirect: requestEnum("RequestRedirect", options.redirect, from?.redirect ?? "follow"),
      credentials: requestEnum("RequestCredentials", options.credentials, from?.credentials ?? "same-origin"),
      mode,
      cache: requestEnum("RequestCache", options.cache, from?.cache ?? "default"),
      referrer: requestReferrer(options.referrer, from?.referrer ?? "about:client"),
      referrerPolicy: requestEnum("ReferrerPolicy", options.referrerPolicy, from?.referrerPolicy ?? ""),
      integrity: options.integrity !== undefined ? String(options.integrity) : (from?.integrity ?? ""),
      keepalive: options.keepalive !== undefined ? Boolean(options.keepalive) : (from?.keepalive ?? false),
    });
    requestEnum("RequestPriority", options.priority, "auto");

    const extracted = extractBody(options.body);
    if (extracted) setBody(this, headers, extracted.bytes, extracted.type);
    else inheritBody(this, headers, inheritedBody);
  }

  get method(): string {
    return requestStateOf(this).method;
  }

  get url(): string {
    return requestStateOf(this).url;
  }

  get headers(): CrHeaders {
    return requestStateOf(this).headers;
  }

  get signal(): CrAbortSignal {
    return requestStateOf(this).signal;
  }

  get redirect(): string {
    return requestStateOf(this).redirect;
  }

  get credentials(): string {
    return requestStateOf(this).credentials;
  }

  get mode(): string {
    return requestStateOf(this).mode;
  }

  get cache(): string {
    return requestStateOf(this).cache;
  }

  get referrer(): string {
    return requestStateOf(this).referrer;
  }

  get referrerPolicy(): string {
    return requestStateOf(this).referrerPolicy;
  }

  get integrity(): string {
    return requestStateOf(this).integrity;
  }

  get keepalive(): boolean {
    return requestStateOf(this).keepalive;
  }

  get destination(): string {
    return "";
  }

  get isHistoryNavigation(): boolean {
    return false;
  }

  get duplex(): string {
    return "half";
  }

  clone(): CrRequest {
    const state = requestStateOf(this);
    const body = bodyOf(this);
    if (body.used) {
      throw new TypeError(`${executing("clone", "Request")}: Request body is already used`);
    }

    const copy = Object.create(CrRequest.prototype) as CrRequest;
    const headers = cloneHeaders(state.headers);
    requestStates.set(copy, {...state, headers, signal: CrAbortSignal.any([state.signal])});
    setBody(copy, headers, body.bytes);

    return copy;
  }
}

defineTag(CrRequest.prototype, "Request");
