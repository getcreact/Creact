import {CrURLSearchParams} from "../../src/globals/url/search-params.js";

export interface ParamsLike {
  append(name: string, value: string): void;
  delete(name: string, value?: string): void;
  get(name: string): string | null;
  getAll(name: string): string[];
  has(name: string, value?: string): boolean;
  set(name: string, value: string): void;
  sort(): void;
  toString(): string;
  readonly size: number;
  entries(): IterableIterator<[string, string]>;
  keys(): IterableIterator<string>;
  values(): IterableIterator<string>;
}

export interface ParamsState {
  entries: [string, string][];
  text: string;
  size: number;
}

export const LONE_HIGH = String.fromCharCode(0xd800);
export const LONE_LOW = String.fromCharCode(0xdc00);
export const PILE_OF_POO = String.fromCodePoint(0x1f4a9);

export function paramsState(params: ParamsLike): ParamsState {
  return {entries: [...params.entries()], text: params.toString(), size: params.size};
}

export function nativeAndCrParams(init?: unknown): [ParamsLike, ParamsLike] {
  const native = new URLSearchParams(init as ConstructorParameters<typeof URLSearchParams>[0]);

  return [native, new CrURLSearchParams(init)];
}
