import {type CrBlob, blobBytes, blobFromBytes, decodeText, isBlob} from "../blob.js";
import {utf8Encode} from "../encoding/utf8.js";
import {CrFormData, isFormData} from "../form-data.js";
import encodeMultipart from "../form-data/multipart-encode.js";
import parseMultipart from "../form-data/multipart-parse.js";
import {CrURLSearchParams} from "../url/search-params.js";
import {executing} from "../webidl/args.js";
import {internalSlot} from "../webidl/brand.js";
import {bufferSourceView} from "../webidl/bytes.js";
import type {CrHeaders} from "./headers.js";
import type {BodyState} from "./types.js";

interface CrStreamController {
  enqueue(chunk: Uint8Array): void;
  close(): void;
  error(reason: unknown): void;
}

type CrReadableStreamConstructor = new (source: {pull(controller: CrStreamController): void}, strategy: {highWaterMark: number}) => object;

interface ExtractedBody {
  readonly bytes: Uint8Array;
  readonly type: string | null;
}

const TEXT_PLAIN = "text/plain;charset=UTF-8";

const bodyStates = new WeakMap<object, BodyState>();

export function bodyOf(owner: unknown): BodyState {
  return internalSlot(bodyStates, owner);
}

export function setBody(owner: object, headers: CrHeaders, bytes: Uint8Array | null, type: string | null = null): void {
  if (type && !headers.has("content-type")) headers.append("content-type", type);

  bodyStates.set(owner, {bytes, used: false, stream: null, headers});
}

function isSearchParams(value: unknown): value is CrURLSearchParams {
  const Native = (globalThis as {URLSearchParams?: new () => object}).URLSearchParams;

  return value instanceof CrURLSearchParams || (typeof Native === "function" && value instanceof Native);
}

export function extractBody(init: unknown): ExtractedBody | null {
  if (init === undefined || init === null) return null;

  if (typeof init === "string") return {bytes: utf8Encode(init), type: TEXT_PLAIN};

  if (isSearchParams(init)) {
    return {
      bytes: utf8Encode(String(init)),
      type: "application/x-www-form-urlencoded;charset=UTF-8",
    };
  }

  if (isFormData(init)) {
    const {body, contentType} = encodeMultipart(init);

    return {bytes: body, type: contentType};
  }

  if (isBlob(init)) return {bytes: blobBytes(init), type: init.type || null};

  const view = bufferSourceView(init);
  if (view) return {bytes: view.slice(), type: null};

  if (typeof (init as {getReader?: unknown}).getReader === "function") {
    throw new TypeError("fetch: ReadableStream bodies are not supported (creact buffers bodies)");
  }

  return {bytes: utf8Encode(String(init)), type: TEXT_PLAIN};
}

function consume(owner: CrBody, method: string): Promise<Uint8Array> {
  const state = bodyOf(owner);
  if (state.used) {
    return Promise.reject(new TypeError(`${executing(method, owner[Symbol.toStringTag])}: body stream already read`));
  }

  if (state.bytes === null) return Promise.resolve(new Uint8Array(0));

  state.used = true;

  return Promise.resolve(state.bytes);
}

function mimeEssence(contentType: string | null): string {
  const [essence = ""] = (contentType ?? "").split(";");

  return essence.trim().toLowerCase();
}

function searchParamsToFormData(text: string): CrFormData {
  const data = new CrFormData();
  for (const [name, value] of new CrURLSearchParams(text)) data.append(name, value);

  return data;
}

function parseFormData(bytes: Uint8Array, contentType: string | null): CrFormData {
  const essence = mimeEssence(contentType);
  if (essence === "multipart/form-data") return parseMultipart(bytes, contentType ?? "");

  if (essence === "application/x-www-form-urlencoded") {
    return searchParamsToFormData(decodeText(bytes));
  }

  throw new TypeError(`Failed to parse body as FormData: unsupported content type "${contentType ?? ""}"`);
}

function readableStreamConstructor(owner: CrBody): CrReadableStreamConstructor {
  const ReadableStream = (globalThis as {ReadableStream?: CrReadableStreamConstructor}).ReadableStream;
  if (typeof ReadableStream === "function") return ReadableStream;

  throw new TypeError(`${owner[Symbol.toStringTag]}.body: this engine has no ReadableStream; read the body with arrayBuffer(), bytes(), text(), json(), blob() or formData()`);
}

function pullWholeBody(owner: CrBody, state: BodyState, bytes: Uint8Array, controller: CrStreamController): void {
  if (state.used) {
    controller.error(new TypeError(`${executing("read", owner[Symbol.toStringTag])}: body stream already read`));

    return;
  }

  state.used = true;
  controller.enqueue(bytes.slice());
  controller.close();
}

function bodyStream(owner: CrBody, state: BodyState, bytes: Uint8Array): object {
  const ReadableStream = readableStreamConstructor(owner);

  return new ReadableStream({pull: (controller) => pullWholeBody(owner, state, bytes, controller)}, {highWaterMark: 0});
}

export abstract class CrBody {
  declare readonly [Symbol.toStringTag]: string;

  get body(): object | null {
    const state = bodyOf(this);
    const {bytes} = state;
    if (bytes === null) return null;

    state.stream ??= bodyStream(this, state, bytes);

    return state.stream;
  }

  get bodyUsed(): boolean {
    return bodyOf(this).used;
  }

  arrayBuffer(): Promise<ArrayBuffer> {
    return consume(this, "arrayBuffer").then((bytes) => bytes.slice().buffer as ArrayBuffer);
  }

  bytes(): Promise<Uint8Array> {
    return consume(this, "bytes").then((bytes) => bytes.slice());
  }

  blob(): Promise<CrBlob> {
    const type = bodyOf(this).headers.get("content-type") ?? "";

    return consume(this, "blob").then((bytes) => blobFromBytes(bytes.slice(), type));
  }

  text(): Promise<string> {
    return consume(this, "text").then(decodeText);
  }

  json(): Promise<unknown> {
    return consume(this, "json").then((bytes) => JSON.parse(decodeText(bytes)) as unknown);
  }

  formData(): Promise<CrFormData> {
    const contentType = bodyOf(this).headers.get("content-type");

    return consume(this, "formData").then((bytes) => parseFormData(bytes, contentType));
  }
}
