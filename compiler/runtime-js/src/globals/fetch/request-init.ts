import type {CrAbortSignal} from "../abort-signal.js";
import {constructing, HTTP_TOKEN} from "../webidl/args.js";
import resolveUrl from "./resolve-url.js";
import type {BodyState} from "./types.js";

const NORMALIZED_METHODS: ReadonlySet<string> = new Set(["DELETE", "GET", "HEAD", "OPTIONS", "POST", "PUT"]);

const FORBIDDEN_METHODS: ReadonlySet<string> = new Set(["CONNECT", "TRACE", "TRACK"]);

const REQUEST_ENUMS = {
  RequestRedirect: ["follow", "error", "manual"],
  RequestCredentials: ["omit", "same-origin", "include"],
  RequestMode: ["navigate", "same-origin", "no-cors", "cors"],
  RequestCache: ["default", "no-store", "reload", "no-cache", "force-cache", "only-if-cached"],
  ReferrerPolicy: ["", "no-referrer", "no-referrer-when-downgrade", "same-origin", "origin", "strict-origin", "origin-when-cross-origin", "strict-origin-when-cross-origin", "unsafe-url"],
  RequestPriority: ["high", "low", "auto"],
} as const satisfies Record<string, readonly string[]>;

type CrRequestEnum = keyof typeof REQUEST_ENUMS;

export type CrRequestEnumValue<Name extends CrRequestEnum> = (typeof REQUEST_ENUMS)[Name][number];

function isEnumValue<Name extends CrRequestEnum>(name: Name, value: string): value is CrRequestEnumValue<Name> {
  return (REQUEST_ENUMS[name] as readonly string[]).includes(value);
}

export function invalidRequest(message: string): TypeError {
  return new TypeError(`${constructing("Request")}: ${message}`);
}

export function requestEnum<Name extends CrRequestEnum>(name: Name, value: unknown, fallback: CrRequestEnumValue<Name>): CrRequestEnumValue<Name> {
  if (value === undefined) return fallback;

  const text = String(value);
  if (!isEnumValue(name, text)) {
    throw invalidRequest(`The provided value '${text}' is not a valid enum value of type ${name}.`);
  }

  return text;
}

export function requestMethod(value: unknown): string {
  const method = String(value);
  if (!HTTP_TOKEN.test(method)) throw invalidRequest(`'${method}' is not a valid HTTP method.`);

  const upper = method.toUpperCase();
  if (FORBIDDEN_METHODS.has(upper)) throw invalidRequest(`'${method}' HTTP method is unsupported.`);

  return NORMALIZED_METHODS.has(upper) ? upper : method;
}

function isSignal(value: unknown): value is CrAbortSignal {
  const signal = value as {aborted?: unknown; addEventListener?: unknown} | null;

  return typeof signal === "object" && signal !== null && typeof signal.aborted === "boolean" && typeof signal.addEventListener === "function";
}

export function requestSignal(value: unknown, fallback: CrAbortSignal | null): CrAbortSignal | null {
  if (value === undefined) return fallback;

  if (value !== null && !isSignal(value)) {
    throw invalidRequest("member signal is not of type AbortSignal.");
  }

  return value;
}

export function requestUrl(input: unknown): string {
  const url = resolveUrl(input);
  if (url.username !== "" || url.password !== "") {
    throw new TypeError(`Request cannot be constructed from a URL that includes credentials: ${String(input)}`);
  }

  return url.href;
}

export function requestReferrer(value: unknown, fallback: string): string {
  if (value === undefined) return fallback;

  const text = String(value);
  if (text === "" || text === "about:client") return text;

  return resolveUrl(text).href;
}

export function checkRequestBody(method: string, hasInitBody: boolean, inherited: BodyState | null): void {
  const inherits = !hasInitBody && inherited !== null && inherited.bytes !== null;
  if ((hasInitBody || inherits) && (method === "GET" || method === "HEAD")) {
    throw invalidRequest("Request with GET/HEAD method cannot have body.");
  }

  if (inherits && inherited.used) {
    throw invalidRequest("Cannot construct a Request with a Request object that has already been used.");
  }
}
