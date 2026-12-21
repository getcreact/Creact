import {isBlob} from "./blob.js";
import {blobUrlRegistry} from "./blob/url-registry.js";
import {basicParse, parseInto} from "./url/parser.js";
import {encodeString, USERINFO_SET} from "./url/percent.js";
import {serializeOrigin} from "./url/origin.js";
import {cannotHaveCredentialsOrPort, hasOpaquePath, serializePath, serializeURL} from "./url/record.js";
import {CrURLSearchParams, ownedSearchParams, resetSearchParams} from "./url/search-params.js";
import {ParserState, type UrlRecord} from "./url/types.js";
import {toUSVString} from "./webidl/args.js";
import {internalSlot} from "./webidl/brand.js";
import {defineTag, installMissing} from "./webidl/define.js";

interface UrlState {
  readonly record: UrlRecord;
  readonly params: CrURLSearchParams;
}

const urlStates = new WeakMap<object, UrlState>();

function urlOf(url: CrURL): UrlState {
  return internalSlot(urlStates, url);
}

function recordOf(url: CrURL): UrlRecord {
  return urlOf(url).record;
}

function apiParse(url: unknown, base: unknown): UrlRecord | null {
  if (base === undefined) return basicParse(toUSVString(url), null);

  const parsedBase = basicParse(toUSVString(base), null);

  return parsedBase === null ? null : basicParse(toUSVString(url), parsedBase);
}

function withoutLeading(text: string, prefix: string): string {
  return text[0] === prefix ? text.slice(1) : text;
}

export class CrURL {
  constructor(url: string, base?: string | CrURL) {
    const record = apiParse(url, base);
    if (record === null) throw new TypeError(`Invalid URL: ${String(url)}`);

    urlStates.set(this, {record, params: ownedSearchParams(record)});
  }

  static canParse(url: string, base?: string | CrURL): boolean {
    return apiParse(url, base) !== null;
  }

  static parse(url: string, base?: string | CrURL): CrURL | null {
    return apiParse(url, base) === null ? null : new CrURL(url, base);
  }

  static createObjectURL(blob: object): string {
    if (!isBlob(blob)) throw new TypeError("Failed to execute 'createObjectURL': parameter 1 is not a Blob.");

    return blobUrlRegistry.register(blob);
  }

  static revokeObjectURL(url: string): void {
    blobUrlRegistry.revoke(toUSVString(url));
  }

  get href(): string {
    return serializeURL(recordOf(this));
  }

  set href(value: string) {
    const state = urlOf(this);
    const parsed = basicParse(toUSVString(value), null);
    if (parsed === null) throw new TypeError(`Invalid URL: ${String(value)}`);

    Object.assign(state.record, parsed);
    resetSearchParams(state.params, parsed.query);
  }

  get origin(): string {
    return serializeOrigin(recordOf(this));
  }

  get protocol(): string {
    return `${recordOf(this).scheme}:`;
  }

  set protocol(value: string) {
    parseInto(`${toUSVString(value)}:`, recordOf(this), ParserState.SchemeStart);
  }

  get username(): string {
    return recordOf(this).username;
  }

  set username(value: string) {
    const record = recordOf(this);
    if (!cannotHaveCredentialsOrPort(record)) {
      record.username = encodeString(toUSVString(value), USERINFO_SET);
    }
  }

  get password(): string {
    return recordOf(this).password;
  }

  set password(value: string) {
    const record = recordOf(this);
    if (!cannotHaveCredentialsOrPort(record)) {
      record.password = encodeString(toUSVString(value), USERINFO_SET);
    }
  }

  get host(): string {
    const record = recordOf(this);
    if (record.host === null) return "";

    return record.port === null ? record.host : `${record.host}:${record.port}`;
  }

  set host(value: string) {
    const record = recordOf(this);
    if (!hasOpaquePath(record)) parseInto(toUSVString(value), record, ParserState.Host);
  }

  get hostname(): string {
    return recordOf(this).host ?? "";
  }

  set hostname(value: string) {
    const record = recordOf(this);
    if (!hasOpaquePath(record)) parseInto(toUSVString(value), record, ParserState.Hostname);
  }

  get port(): string {
    const port = recordOf(this).port;

    return port === null ? "" : String(port);
  }

  set port(value: string) {
    const record = recordOf(this);
    const input = toUSVString(value);
    if (cannotHaveCredentialsOrPort(record)) return;

    if (input === "") record.port = null;
    else parseInto(input, record, ParserState.Port);
  }

  get pathname(): string {
    return serializePath(recordOf(this));
  }

  set pathname(value: string) {
    const record = recordOf(this);
    if (hasOpaquePath(record)) return;

    record.path = [];
    parseInto(toUSVString(value), record, ParserState.PathStart);
  }

  get search(): string {
    const query = recordOf(this).query;

    return query === null || query === "" ? "" : `?${query}`;
  }

  set search(value: string) {
    const {record, params} = urlOf(this);
    const input = toUSVString(value);
    if (input === "") {
      record.query = null;
      resetSearchParams(params, null);

      return;
    }
    record.query = "";
    parseInto(withoutLeading(input, "?"), record, ParserState.Query);
    resetSearchParams(params, record.query);
  }

  get searchParams(): CrURLSearchParams {
    return urlOf(this).params;
  }

  get hash(): string {
    const fragment = recordOf(this).fragment;

    return fragment === null || fragment === "" ? "" : `#${fragment}`;
  }

  set hash(value: string) {
    const record = recordOf(this);
    const input = toUSVString(value);
    if (input === "") {
      record.fragment = null;

      return;
    }
    record.fragment = "";
    parseInto(withoutLeading(input, "#"), record, ParserState.Fragment);
  }

  toString(): string {
    return this.href;
  }

  toJSON(): string {
    return this.href;
  }
}

defineTag(CrURL.prototype, "URL");

export function installURL(globals: object): void {
  installMissing(globals, {URL: CrURL, URLSearchParams: CrURLSearchParams});
}
