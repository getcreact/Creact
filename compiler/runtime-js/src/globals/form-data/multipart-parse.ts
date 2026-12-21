import {fileFromBytes} from "../blob/file.js";
import {utf8Decode} from "../encoding/decoders.js";
import {utf8Encode} from "../encoding/utf8.js";
import {CrFormData} from "../form-data.js";
import indexOfBytes from "./byte-search.js";

const DASH = 0x2d;
const CR = 0x0d;
const LF = 0x0a;
const CRLF_LENGTH = 2;
const HEAD_END = utf8Encode("\r\n\r\n");
const HEADER_PARAMETER = /\s*;\s*([^=;\s]+)\s*=\s*(?:"((?:[^"\\]|\\.)*)"|"([^"]*)"|([^;\s]*))/y;

interface RawPart {
  readonly head: string;
  readonly content: Uint8Array;
  readonly end: number;
}

interface PartHeaders {
  readonly disposition: string;
  readonly type: string;
}

function unescapeParameter(text: string): string {
  return text.replace(/\\"/g, '"').replace(/%0A/gi, "\n").replace(/%0D/gi, "\r").replace(/%22/g, '"');
}

function headerParameters(header: string): Map<string, string> {
  const parameters = new Map<string, string>();
  const pattern = new RegExp(HEADER_PARAMETER);
  pattern.lastIndex = Math.max(header.indexOf(";"), 0);
  for (let match = pattern.exec(header); match; match = pattern.exec(header)) {
    const [, rawName = "", escaped, quoted, bare] = match;
    const value = escaped ?? quoted;
    const name = rawName.toLowerCase();
    if (!parameters.has(name)) parameters.set(name, value !== undefined ? unescapeParameter(value) : (bare ?? ""));
  }

  return parameters;
}

function multipartError(reason: string): TypeError {
  return new TypeError(`Failed to parse body as FormData: ${reason}`);
}

function isClosingDelimiter(body: Uint8Array, at: number): boolean {
  return body[at] === DASH && body[at + 1] === DASH;
}

function startsWithCrlf(body: Uint8Array, at: number): boolean {
  return body[at] === CR && body[at + 1] === LF;
}

function readPart(body: Uint8Array, lineEnd: number, partEnd: Uint8Array): RawPart {
  const end = indexOfBytes(body, partEnd, lineEnd);
  const headEnd = indexOfBytes(end < 0 ? body : body.subarray(0, end), HEAD_END, lineEnd);
  if (headEnd < 0) throw multipartError("unterminated part headers");

  if (end < 0) throw multipartError("no closing boundary");

  return {
    head: utf8Decode(body.subarray(lineEnd + CRLF_LENGTH, headEnd)),
    content: body.subarray(headEnd + HEAD_END.length, end),
    end,
  };
}

function partHeaders(head: string): PartHeaders {
  let disposition = "";
  let type = "";
  for (const line of head.split("\r\n")) {
    const colon = line.indexOf(":");
    if (colon < 0) continue;

    const name = line.slice(0, colon).trim().toLowerCase();
    if (name === "content-disposition") disposition = line.slice(colon + 1).trim();
    else if (name === "content-type") type = line.slice(colon + 1).trim();
  }

  return {disposition, type};
}

function addPart(data: CrFormData, head: string, content: Uint8Array): void {
  const {disposition, type} = partHeaders(head);
  const parameters = headerParameters(disposition);
  const name = parameters.get("name");
  if (!/^form-data\s*(;|$)/i.test(disposition) || name === undefined) {
    throw multipartError("part without a form-data name");
  }

  const filename = parameters.get("filename");
  if (filename === undefined) {
    data.append(name, utf8Decode(content));

    return;
  }

  data.append(name, fileFromBytes(content.slice(), filename, type || "text/plain", Date.now()));
}

export default function parseMultipart(body: Uint8Array, contentType: string): CrFormData {
  const boundary = headerParameters(contentType).get("boundary");
  if (!boundary) throw multipartError("no boundary in the content type");

  const delimiter = utf8Encode(`--${boundary}`);
  const partEnd = utf8Encode(`\r\n--${boundary}`);
  const data = new CrFormData();
  let at = indexOfBytes(body, delimiter, 0);
  if (at < 0) throw multipartError("no opening boundary");

  for (;;) {
    at += delimiter.length;
    if (isClosingDelimiter(body, at)) return data;

    if (!startsWithCrlf(body, at)) throw multipartError("malformed boundary line");

    const part = readPart(body, at, partEnd);
    addPart(data, part.head, part.content);
    at = part.end + CRLF_LENGTH;
  }
}
