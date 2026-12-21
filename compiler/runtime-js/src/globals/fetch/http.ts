import {removeAbortAlgorithm} from "../abort-signal.js";
import {ADD_ABORT_ALGORITHM} from "../abort-algorithm.js";
import {type CrHttpRequestInit, type CrHttpResult, type CrPlatformShim, platformShim} from "../platform-shim.js";
import {withoutFragment} from "../webidl/location.js";
import {bodyOf} from "./body.js";
import fetchError from "./fetch-error.js";
import {type CrHeaders, headerList, headersFromPairs} from "./headers.js";
import {type CrRequest, requestStateOf} from "./request.js";
import {type CrResponse, emptyResponse, makeResponse, NULL_BODY_STATUSES, REDIRECT_STATUSES} from "./response.js";
import type {RequestState} from "./types.js";

type CrResolveResponse = (response: CrResponse) => void;

type CrRejectFetch = (reason: unknown) => void;

function flatHeaders(headers: CrHeaders): string[] {
  const flat: string[] = [];
  for (const [name, value] of headerList(headers)) flat.push(name, value);

  if (!headers.has("accept")) flat.push("accept", "*/*");

  return flat;
}

function responseFromResult(request: RequestState, url: string, result: CrHttpResult): CrResponse {
  if (result.status === 0) throw fetchError(result.error || "network error");

  if (request.redirect === "error" && result.redirected) {
    throw fetchError(`redirect mode is "error" but ${url} redirected`);
  }

  if (request.redirect === "manual" && REDIRECT_STATUSES.has(result.status)) {
    return emptyResponse("opaqueredirect", 0, headersFromPairs([]), url);
  }

  const nullBody = NULL_BODY_STATUSES.has(result.status) || request.method === "HEAD";
  const bytes = nullBody ? null : new Uint8Array(result.body ?? new ArrayBuffer(0));

  return makeResponse(
    {
      type: "basic",
      url: withoutFragment(result.url || url),
      redirected: result.redirected,
      status: result.status,
      statusText: result.statusText,
      headers: headersFromPairs(result.headers),
    },
    bytes,
  );
}

function httpRequestInit(request: CrRequest, state: RequestState): CrHttpRequestInit {
  const body = bodyOf(request).bytes;

  return {
    method: state.method,
    url: withoutFragment(state.url),
    headers: flatHeaders(state.headers),
    body: body ? (body.slice().buffer as ArrayBuffer) : null,
    redirect: state.redirect,
    timeoutMs: 0,
  };
}

function sendHttpRequest(shim: CrPlatformShim, request: CrRequest, resolve: CrResolveResponse, reject: CrRejectFetch): void {
  const state = requestStateOf(request);
  const init = httpRequestInit(request, state);
  const {signal} = state;
  let id = 0;
  let settled = false;
  const onAbort = (): void => {
    if (settled) return;

    settled = true;
    if (id > 0) shim.httpCancel(id);
    reject(signal.reason);
  };
  signal[ADD_ABORT_ALGORITHM](onAbort);

  try {
    id = shim.httpFetch(init, (result) => {
      if (settled) return;

      settled = true;
      removeAbortAlgorithm(signal, onAbort);
      try {
        resolve(responseFromResult(state, init.url, result));
      } catch (error) {
        reject(error);
      }
    });
  } catch (error) {
    settled = true;
    removeAbortAlgorithm(signal, onAbort);
    reject(fetchError(error instanceof Error ? error.message : String(error)));
  }
}

export function isHttpProtocol(protocol: string): boolean {
  return protocol === "http:" || protocol === "https:";
}

export function fetchHttp(request: CrRequest, resolve: CrResolveResponse, reject: CrRejectFetch): void {
  const shim = platformShim();
  if (!shim?.httpAvailable()) {
    reject(new TypeError("fetch is not available: the host installed no HTTP sink (creact_host_set_http)"));

    return;
  }

  sendHttpRequest(shim, request, resolve, reject);
}
