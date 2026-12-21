import {isIterable, isObjectLike, toUSVString} from "../webidl/args.js";
import {internalSlot} from "../webidl/brand.js";
import {defineTag} from "../webidl/define.js";
import {type Entry, entryValues, liveIterator, setEntry} from "../webidl/entries.js";
import {QUESTION_MARK} from "./code-points.js";
import {encodeString, FORM_SET, percentDecode} from "./percent.js";
import type {UrlRecord} from "./types.js";

type Pair = Entry<string>;

interface ParamsState {
  readonly list: Pair[];
  readonly owner: UrlRecord | null;
}

const paramsStates = new WeakMap<object, ParamsState>();

function formDecode(text: string): string {
  return percentDecode(text.replace(/\+/g, " "));
}

function parseForm(input: string): Pair[] {
  const pairs: Pair[] = [];
  for (const sequence of input.split("&")) {
    if (sequence === "") continue;

    const equals = sequence.indexOf("=");
    const name = equals < 0 ? sequence : sequence.slice(0, equals);
    const value = equals < 0 ? "" : sequence.slice(equals + 1);
    pairs.push([formDecode(name), formDecode(value)]);
  }

  return pairs;
}

function serializeForm(list: readonly Pair[]): string {
  return list.map(([name, value]) => `${encodeString(name, FORM_SET, true)}=${encodeString(value, FORM_SET, true)}`).join("&");
}

function paramsOf(params: CrURLSearchParams): ParamsState {
  return internalSlot(paramsStates, params);
}

function updateOwner(state: ParamsState): void {
  if (state.owner === null) return;

  const serialized = serializeForm(state.list);
  state.owner.query = serialized === "" ? null : serialized;
}

function removeWhere(list: Pair[], matches: (pair: Pair) => boolean): void {
  let kept = 0;
  for (const pair of list) if (!matches(pair)) list[kept++] = pair;
  list.length = kept;
}

function matchesPair(pair: Pair, name: string, value: string | null): boolean {
  return pair[0] === name && (value === null || pair[1] === value);
}

function pairsFromSequence(init: Iterable<unknown>): Pair[] {
  const pairs: Pair[] = [];
  for (const item of init) {
    if (!isIterable(item)) throw new TypeError("URLSearchParams: each pair must be a sequence");

    const pair = Array.from(item);
    if (pair.length !== 2) throw new TypeError("URLSearchParams: each pair must have exactly two items");

    pairs.push([toUSVString(pair[0]), toUSVString(pair[1])]);
  }

  return pairs;
}

function pairsFromRecord(record: Readonly<Record<string, unknown>>): Pair[] {
  return Object.keys(record).map((key): Pair => [toUSVString(key), toUSVString(record[key])]);
}

function initialList(init: unknown): Pair[] {
  if (init === undefined) return [];

  if (isObjectLike(init)) return isIterable(init) ? pairsFromSequence(init) : pairsFromRecord(init as Record<string, unknown>);

  const query = toUSVString(init);

  return parseForm(query.charCodeAt(0) === QUESTION_MARK ? query.slice(1) : query);
}

function optionalUSV(value: string | undefined): string | null {
  return value === undefined ? null : toUSVString(value);
}

export class CrURLSearchParams {
  constructor(init?: unknown) {
    paramsStates.set(this, {list: initialList(init), owner: null});
  }

  get size(): number {
    return paramsOf(this).list.length;
  }

  append(name: string, value: string): void {
    const state = paramsOf(this);
    state.list.push([toUSVString(name), toUSVString(value)]);
    updateOwner(state);
  }

  delete(name: string, value?: string): void {
    const state = paramsOf(this);
    const wantedName = toUSVString(name);
    const wantedValue = optionalUSV(value);
    removeWhere(state.list, (pair) => matchesPair(pair, wantedName, wantedValue));
    updateOwner(state);
  }

  get(name: string): string | null {
    const wantedName = toUSVString(name);
    const pair = paramsOf(this).list.find((candidate) => candidate[0] === wantedName);

    return pair === undefined ? null : pair[1];
  }

  getAll(name: string): string[] {
    return entryValues(paramsOf(this).list, toUSVString(name));
  }

  has(name: string, value?: string): boolean {
    const wantedName = toUSVString(name);
    const wantedValue = optionalUSV(value);

    return paramsOf(this).list.some((pair) => matchesPair(pair, wantedName, wantedValue));
  }

  set(name: string, value: string): void {
    const state = paramsOf(this);
    setEntry(state.list, [toUSVString(name), toUSVString(value)]);
    updateOwner(state);
  }

  sort(): void {
    const state = paramsOf(this);
    state.list.sort((left, right) => (left[0] < right[0] ? -1 : left[0] > right[0] ? 1 : 0));
    updateOwner(state);
  }

  toString(): string {
    return serializeForm(paramsOf(this).list);
  }

  forEach(callback: (value: string, name: string, params: CrURLSearchParams) => void, thisArg?: unknown): void {
    const list = paramsOf(this).list;
    for (let index = 0; index < list.length; index++) callback.call(thisArg, list[index][1], list[index][0], this);
  }

  entries(): IterableIterator<[string, string]> {
    return liveIterator(paramsOf(this).list, (pair): Pair => [pair[0], pair[1]]);
  }

  keys(): IterableIterator<string> {
    return liveIterator(paramsOf(this).list, (pair) => pair[0]);
  }

  values(): IterableIterator<string> {
    return liveIterator(paramsOf(this).list, (pair) => pair[1]);
  }

  [Symbol.iterator](): IterableIterator<[string, string]> {
    return this.entries();
  }
}

defineTag(CrURLSearchParams.prototype, "URLSearchParams");

export function resetSearchParams(params: CrURLSearchParams, query: string | null): void {
  const list = paramsOf(params).list;
  list.length = 0;
  if (query !== null) list.push(...parseForm(query));
}

export function ownedSearchParams(owner: UrlRecord): CrURLSearchParams {
  const params = new CrURLSearchParams();
  paramsStates.set(params, {list: owner.query === null ? [] : parseForm(owner.query), owner});

  return params;
}
