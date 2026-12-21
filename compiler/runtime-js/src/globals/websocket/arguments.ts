import {blobBytes, isBlob} from "../blob.js";
import {CrDOMException} from "../dom-exception.js";
import {utf8Length} from "../encoding/utf8.js";
import {CrURL} from "../url.js";
import {constructing, executing, HTTP_TOKEN} from "../webidl/args.js";
import {bufferSourceView} from "../webidl/bytes.js";
import {locationHref} from "../webidl/location.js";

const NORMAL_CLOSURE = 1000;

const MAX_CLOSE_REASON_BYTES = 123;

interface CrSocketPayload {
  readonly payload: string | ArrayBuffer;
  readonly size: number;
}

function syntaxError(message: string): CrDOMException {
  return new CrDOMException(`${constructing("WebSocket")}: ${message}`, "SyntaxError");
}

function parseSocketUrl(text: string): CrURL {
  try {
    return new CrURL(text, locationHref());
  } catch {
    throw syntaxError(`The URL '${text}' is invalid.`);
  }
}

export function socketUrl(input: unknown): CrURL {
  const url = parseSocketUrl(String(input));
  if (url.protocol === "http:") url.protocol = "ws:";
  else if (url.protocol === "https:") url.protocol = "wss:";

  if (url.protocol !== "ws:" && url.protocol !== "wss:") {
    throw syntaxError(`The URL's scheme must be either 'http', 'https', 'ws', or 'wss'. '${url.protocol.slice(0, -1)}' is not allowed.`);
  }

  if (url.href.includes("#")) {
    throw syntaxError(`The URL contains a fragment identifier ('${url.hash}'). Fragment identifiers are not allowed in WebSocket URLs.`);
  }

  return url;
}

export function socketProtocols(protocols: unknown): string[] {
  if (protocols === undefined) return [];

  const list = typeof protocols === "string" ? [protocols] : Array.from(protocols as Iterable<unknown>, String);
  const seen = new Set<string>();
  for (const protocol of list) {
    if (!HTTP_TOKEN.test(protocol)) throw syntaxError(`The subprotocol '${protocol}' is invalid.`);

    if (seen.has(protocol)) throw syntaxError(`The subprotocol '${protocol}' is duplicated.`);

    seen.add(protocol);
  }

  return list;
}

export function sendPayload(data: unknown): CrSocketPayload {
  if (typeof data === "string") return {payload: data, size: utf8Length(data)};

  const view = isBlob(data) ? blobBytes(data) : bufferSourceView(data);
  if (view) {
    const bytes = view.slice();

    return {payload: bytes.buffer as ArrayBuffer, size: bytes.length};
  }

  const text = String(data);

  return {payload: text, size: utf8Length(text)};
}

export function closeCode(code: unknown): number {
  if (code === undefined) return NORMAL_CLOSURE;

  const value = Math.trunc(Number(code));
  if (value !== NORMAL_CLOSURE && !(value >= 3000 && value <= 4999)) {
    throw new CrDOMException(`${executing("close", "WebSocket")}: The close code must be either 1000, or between 3000 and 4999. ${value} is neither.`, "InvalidAccessError");
  }

  return value;
}

export function closeReason(reason: unknown): string {
  const text = reason === undefined ? "" : String(reason);
  if (utf8Length(text) > MAX_CLOSE_REASON_BYTES) {
    throw new CrDOMException(`${executing("close", "WebSocket")}: The close reason must not be greater than 123 UTF-8 bytes.`, "SyntaxError");
  }

  return text;
}
