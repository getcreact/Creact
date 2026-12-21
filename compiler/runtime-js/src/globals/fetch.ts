import {fetchHttp, isHttpProtocol} from "./fetch/http.js";
import fetchError from "./fetch/fetch-error.js";
import {CrHeaders} from "./fetch/headers.js";
import {fetchLocal, isLocalProtocol} from "./fetch/local.js";
import {CrRequest, requestStateOf} from "./fetch/request.js";
import {CrResponse} from "./fetch/response.js";
import type {CrRequestInit} from "./fetch/types.js";
import {installFormData} from "./form-data.js";
import {CrURL} from "./url.js";
import {installMissing} from "./webidl/define.js";

export function crFetch(input: string | CrURL | CrRequest, init?: CrRequestInit | null): Promise<CrResponse> {
  return new Promise<CrResponse>((resolve, reject) => {
    const request = new CrRequest(input, init);
    const state = requestStateOf(request);
    if (state.signal.aborted) {
      reject(state.signal.reason);

      return;
    }

    const protocol = new CrURL(state.url).protocol;
    if (isHttpProtocol(protocol)) {
      fetchHttp(request, resolve, reject);

      return;
    }

    if (!isLocalProtocol(protocol)) throw fetchError(`unsupported URL scheme "${protocol}"`);

    resolve(fetchLocal(state, protocol));
  });
}

export function installFetch(globals: object): void {
  installMissing(globals, {fetch: crFetch, Headers: CrHeaders, Request: CrRequest, Response: CrResponse});
  installFormData(globals);
}
