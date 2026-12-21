import {utf8Encode} from "../encoding/utf8.js";
import {constructing, executing, HTTP_TOKEN, requireArgs} from "../webidl/args.js";
import {internalSlot} from "../webidl/brand.js";
import {defineTag} from "../webidl/define.js";
import {type Entry, entryValues, liveIterator, removeEntries, setEntry} from "../webidl/entries.js";
import type {CrHeadersInit} from "./types.js";

const HTTP_WHITESPACE = /^[\t\n\r ]+|[\t\n\r ]+$/g;

const INVALID_VALUE = /[\0\r\n]|[^\0-\xff]/;

const NON_LATIN1 = /[^\0-\xff]/;

type CrHeaderEntry = Entry<string>;

interface HeadersState {
  readonly list: CrHeaderEntry[];
  immutable: boolean;
}

const headersStates = new WeakMap<object, HeadersState>();

function headersStateOf(headers: unknown): HeadersState {
  return internalSlot(headersStates, headers, "a Headers");
}

function headerName(name: unknown): string {
  const text = String(name);
  if (!HTTP_TOKEN.test(text)) throw new TypeError(`Headers: invalid header name "${text}"`);

  return text.toLowerCase();
}

function headerValue(value: unknown): string {
  const text = String(value).replace(HTTP_WHITESPACE, "");
  if (INVALID_VALUE.test(text)) throw new TypeError(`Headers: invalid header value "${text}"`);

  return text;
}

function mutableList(headers: CrHeaders): CrHeaderEntry[] {
  const state = headersStateOf(headers);
  if (state.immutable) throw new TypeError("Headers are immutable");

  return state.list;
}

function sortAndCombine(list: readonly CrHeaderEntry[]): CrHeaderEntry[] {
  const names = Array.from(new Set(list.map((entry) => entry[0]))).sort();
  const combined: CrHeaderEntry[] = [];
  for (const name of names) {
    const values = entryValues(list, name);
    if (name === "set-cookie") for (const value of values) combined.push([name, value]);
    else combined.push([name, values.join(", ")]);
  }

  return combined;
}

function fillHeaders(headers: CrHeaders, init: unknown): void {
  if (init === undefined) return;

  if (init === null || (typeof init !== "object" && typeof init !== "function")) {
    throw new TypeError(`${constructing("Headers")}: The provided value is not of type '(record<ByteString, ByteString> or sequence<sequence<ByteString>>)'.`);
  }

  if (!(Symbol.iterator in init)) {
    for (const [name, value] of Object.entries(init as Record<string, string>)) headers.append(name, value);

    return;
  }

  for (const pair of init as Iterable<Iterable<string>>) {
    const entry = typeof pair === "string" ? [] : Array.from(pair);
    if (entry.length !== 2) {
      throw new TypeError(`${constructing("Headers")}: Invalid value: each header needs a name and a value`);
    }

    const [name, value] = entry as [string, string];
    headers.append(name, value);
  }
}

export class CrHeaders {
  constructor(init?: CrHeadersInit) {
    headersStates.set(this, {list: [], immutable: false});
    fillHeaders(this, init);
  }

  append(...args: [name: string, value: string]): void {
    const [name, value] = args;
    requireArgs(executing("append", "Headers"), args.length, 2);
    const entry: CrHeaderEntry = [headerName(name), headerValue(value)];
    mutableList(this).push(entry);
  }

  delete(...args: [name: string]): void {
    const [name] = args;
    requireArgs(executing("delete", "Headers"), args.length);
    removeEntries(mutableList(this), headerName(name));
  }

  get(...args: [name: string]): string | null {
    const [name] = args;
    requireArgs(executing("get", "Headers"), args.length);
    const values = entryValues(headersStateOf(this).list, headerName(name));

    return values.length > 0 ? values.join(", ") : null;
  }

  getSetCookie(): string[] {
    return entryValues(headersStateOf(this).list, "set-cookie");
  }

  has(...args: [name: string]): boolean {
    const [name] = args;
    requireArgs(executing("has", "Headers"), args.length);
    const key = headerName(name);

    return headersStateOf(this).list.some((entry) => entry[0] === key);
  }

  set(...args: [name: string, value: string]): void {
    const [name, value] = args;
    requireArgs(executing("set", "Headers"), args.length, 2);
    const entry: CrHeaderEntry = [headerName(name), headerValue(value)];
    setEntry(mutableList(this), entry);
  }

  forEach(callback: (value: string, key: string, parent: CrHeaders) => void, thisArg?: unknown): void {
    if (typeof callback !== "function") {
      throw new TypeError(`${executing("forEach", "Headers")}: The callback provided as parameter 1 is not a function.`);
    }

    for (const [name, value] of sortAndCombine(headersStateOf(this).list)) callback.call(thisArg, value, name, this);
  }

  entries(): IterableIterator<CrHeaderEntry> {
    return liveIterator(sortAndCombine(headersStateOf(this).list), (entry): CrHeaderEntry => [entry[0], entry[1]]);
  }

  keys(): IterableIterator<string> {
    return liveIterator(sortAndCombine(headersStateOf(this).list), (entry) => entry[0]);
  }

  values(): IterableIterator<string> {
    return liveIterator(sortAndCombine(headersStateOf(this).list), (entry) => entry[1]);
  }

  [Symbol.iterator](): IterableIterator<CrHeaderEntry> {
    return this.entries();
  }
}

defineTag(CrHeaders.prototype, "Headers");

function asByteString(value: string): string {
  if (!NON_LATIN1.test(value)) return value;

  let byteString = "";
  for (const byte of utf8Encode(value)) byteString += String.fromCharCode(byte);

  return byteString;
}

function appendHostHeader(headers: CrHeaders, name: string, value: string): void {
  try {
    headers.append(name, asByteString(value));
  } catch {}
}

export function headersFromPairs(pairs: readonly string[]): CrHeaders {
  const headers = new CrHeaders();
  for (let index = 0; index + 1 < pairs.length; index += 2) {
    appendHostHeader(headers, pairs[index] ?? "", pairs[index + 1] ?? "");
  }
  headersStateOf(headers).immutable = true;

  return headers;
}

export function cloneHeaders(source: CrHeaders): CrHeaders {
  const headers = new CrHeaders();
  const {list, immutable} = headersStateOf(source);
  headersStates.set(headers, {list: list.map((entry): CrHeaderEntry => [entry[0], entry[1]]), immutable});

  return headers;
}

export function headerList(headers: CrHeaders): readonly (readonly [string, string])[] {
  return headersStateOf(headers).list;
}
