import {basicParse} from "./parser.js";
import {serializePath} from "./record.js";
import type {UrlRecord} from "./types.js";

const TUPLE_ORIGIN_SCHEMES: ReadonlySet<string> = new Set(["ftp", "http", "https", "ws", "wss"]);

export function serializeOrigin(url: UrlRecord): string {
  if (url.scheme === "blob") {
    const inner = basicParse(serializePath(url), null);

    return inner !== null && (inner.scheme === "http" || inner.scheme === "https") ? serializeOrigin(inner) : "null";
  }
  if (!TUPLE_ORIGIN_SCHEMES.has(url.scheme)) return "null";

  return `${url.scheme}://${url.host}${url.port === null ? "" : `:${url.port}`}`;
}
