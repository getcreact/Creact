import type {UrlRecord} from "./types.js";

const SPECIAL_PORTS: ReadonlyMap<string, number | null> = new Map<string, number | null>([
  ["ftp", 21],
  ["file", null],
  ["http", 80],
  ["https", 443],
  ["ws", 80],
  ["wss", 443],
]);

export function createUrlRecord(): UrlRecord {
  return {
    scheme: "",
    username: "",
    password: "",
    host: null,
    port: null,
    path: [],
    query: null,
    fragment: null,
  };
}

export function isSpecialScheme(scheme: string): boolean {
  return SPECIAL_PORTS.has(scheme);
}

export function isSpecial(url: UrlRecord): boolean {
  return SPECIAL_PORTS.has(url.scheme);
}

export function defaultPort(scheme: string): number | null | undefined {
  return SPECIAL_PORTS.get(scheme);
}

export function includesCredentials(url: UrlRecord): boolean {
  return url.username !== "" || url.password !== "";
}

export function cannotHaveCredentialsOrPort(url: UrlRecord): boolean {
  return url.host === null || url.host === "" || url.scheme === "file";
}

export function hasOpaquePath(url: UrlRecord): boolean {
  return typeof url.path === "string";
}

export function pathSegments(url: UrlRecord): string[] {
  if (typeof url.path === "string") throw new TypeError("creact: a URL with an opaque path has no path segments");

  return url.path;
}

export function serializePath(url: UrlRecord): string {
  if (typeof url.path === "string") return url.path;

  let serialized = "";
  for (const segment of url.path) serialized += `/${segment}`;

  return serialized;
}

function serializeAuthority(url: UrlRecord, host: string): string {
  let authority = "//";
  if (includesCredentials(url)) {
    authority += url.username;
    if (url.password !== "") authority += `:${url.password}`;
    authority += "@";
  }
  authority += host;
  if (url.port !== null) authority += `:${url.port}`;

  return authority;
}

function needsPathSeparator(url: UrlRecord): boolean {
  return url.host === null && typeof url.path !== "string" && url.path.length > 1 && url.path[0] === "";
}

export function serializeURL(url: UrlRecord): string {
  let serialized = `${url.scheme}:`;
  if (url.host !== null) serialized += serializeAuthority(url, url.host);
  else if (needsPathSeparator(url)) serialized += "/.";
  serialized += serializePath(url);
  if (url.query !== null) serialized += `?${url.query}`;
  if (url.fragment !== null) serialized += `#${url.fragment}`;

  return serialized;
}
