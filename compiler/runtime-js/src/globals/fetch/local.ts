import {blobBytes, isBlob} from "../blob.js";
import {blobUrlRegistry} from "../blob/url-registry.js";
import {withoutFragment} from "../webidl/location.js";
import decodeDataUrl from "./data-url.js";
import fetchError from "./fetch-error.js";
import {headersFromPairs} from "./headers.js";
import type {RequestState} from "./types.js";
import {type CrResponse, makeResponse} from "./response.js";

function localResponse(url: string, type: string, bytes: Uint8Array): CrResponse {
  const headers = headersFromPairs(["content-type", type, "content-length", String(bytes.length)]);

  return makeResponse({type: "basic", url: withoutFragment(url), redirected: false, status: 200, statusText: "OK", headers}, bytes);
}

function fetchDataUrl(request: RequestState): CrResponse {
  const data = decodeDataUrl(request.url);
  if (!data) throw fetchError("invalid data: URL");

  return localResponse(request.url, data.type, data.bytes);
}

function fetchBlobUrl(request: RequestState): CrResponse {
  const blob = blobUrlRegistry.get(request.url);
  if (request.method !== "GET") throw fetchError("blob: URLs only support GET");

  if (!isBlob(blob)) throw fetchError(`no blob is registered for ${request.url}`);

  return localResponse(request.url, blob.type, blobBytes(blob));
}

export function isLocalProtocol(protocol: string): boolean {
  return protocol === "data:" || protocol === "blob:";
}

export function fetchLocal(request: RequestState, protocol: string): CrResponse {
  return protocol === "data:" ? fetchDataUrl(request) : fetchBlobUrl(request);
}
