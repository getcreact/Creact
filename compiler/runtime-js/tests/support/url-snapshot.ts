import {expect} from "bun:test";

import {CrURL} from "../../src/globals/url.js";

export const URL_GETTERS = ["href", "origin", "protocol", "username", "password", "host", "hostname", "port", "pathname", "search", "hash"] as const;

export type UrlGetter = (typeof URL_GETTERS)[number];

export type UrlLike = Record<UrlGetter, string>;

export type UrlSnapshot = UrlLike | "failure";

const SPEC_OVERRIDES: Record<string, Partial<UrlLike>> = {
  "blob:file:///x": {origin: "null"},
  "blob:file:///C:/x": {origin: "null"},
  "blob:ftp://example.com/uuid": {origin: "null"},
  "blob:ws://example.com/uuid": {origin: "null"},
  "x|file:///C:": {href: "file:///C:/x", pathname: "/C:/x"},
};

export function snapshotOf(url: UrlLike): UrlLike {
  const snapshot = {} as UrlLike;

  for (const key of URL_GETTERS) {
    snapshot[key] = url[key];
  }

  return snapshot;
}

function parseWith(make: () => UrlLike): UrlSnapshot {
  try {
    return snapshotOf(make());
  } catch (error) {
    expect(error).toBeInstanceOf(TypeError);
    return "failure";
  }
}

export function crUrlSnapshot(input: string, base?: string): UrlSnapshot {
  return parseWith(() => (base === undefined ? new CrURL(input) : new CrURL(input, base)));
}

export function specUrlSnapshot(input: string, base?: string): UrlSnapshot {
  const result = parseWith(() => (base === undefined ? new URL(input) : new URL(input, base)));
  const override = SPEC_OVERRIDES[base === undefined ? input : `${input}|${base}`];

  return override !== undefined && result !== "failure" ? {...result, ...override} : result;
}

export function inputLabel(input: string, base?: string): string {
  return base === undefined ? JSON.stringify(input) : `${JSON.stringify(input)} against ${JSON.stringify(base)}`;
}

export function labelledInputs(inputs: readonly string[]): [string, string][] {
  return inputs.map((input) => [inputLabel(input), input]);
}
