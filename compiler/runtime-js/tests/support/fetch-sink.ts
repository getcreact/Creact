import {utf8Decode} from "../../src/globals/encoding/decoders.js";
import {utf8Encode} from "../../src/globals/encoding/utf8.js";
import type {FakeHttpCall} from "./fake-platform-types.js";

export function bytesOf(text: string): ArrayBuffer {
  return utf8Encode(text).slice().buffer as ArrayBuffer;
}

export function requestBodyText(call: FakeHttpCall): string {
  const body = call.request.body;
  if (!body) throw new Error("the request has no body");

  return utf8Decode(new Uint8Array(body));
}

export function requestHeader(call: FakeHttpCall, name: string): string | undefined {
  const headers = call.request.headers;
  const index = headers.indexOf(name);

  return index >= 0 ? headers[index + 1] : undefined;
}
