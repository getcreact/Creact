function splitHref(href: string): {path: string; query: string; hash: string} {
  const hashAt = href.indexOf("#");
  const hash = hashAt >= 0 ? href.slice(hashAt) : "";
  const base = hashAt >= 0 ? href.slice(0, hashAt) : href;
  const queryAt = base.indexOf("?");

  return {
    path: queryAt >= 0 ? base.slice(0, queryAt) : base,
    query: queryAt >= 0 ? base.slice(queryAt + 1) : "",
    hash,
  };
}

function decodePart(part: string): string {
  try {
    return decodeURIComponent(part.replace(/\+/g, " "));
  } catch {
    return part;
  }
}

interface CrQueryPart {
  readonly raw: string;
  readonly key: string;
  readonly value: string;
}

function queryParts(query: string): CrQueryPart[] {
  return query
    .split("&")
    .filter((raw) => raw.length > 0)
    .map((raw) => {
      const equals = raw.indexOf("=");
      const key = decodePart(equals < 0 ? raw : raw.slice(0, equals));

      return {raw, key, value: equals < 0 ? "" : raw.slice(equals + 1)};
    });
}

export function queryParam(search: string, name: string): string | null {
  const query = search.charAt(0) === "?" ? search.slice(1) : search;
  const part = queryParts(query).find((candidate) => candidate.key === name);

  return part ? decodePart(part.value) : null;
}

export function replaceQueryParam(href: string, name: string, value: string): string {
  const {path, query, hash} = splitHref(href);
  const kept = queryParts(query)
    .filter((part) => part.key !== name)
    .map((part) => part.raw);
  kept.push(`${encodeURIComponent(name)}=${encodeURIComponent(value)}`);

  return `${path}?${kept.join("&")}${hash}`;
}

const TRUTHY: ReadonlySet<string> = new Set(["", "1", "true", "on", "yes", "show"]);

const FALSY: ReadonlySet<string> = new Set(["0", "false", "off", "no", "hide"]);

export function parseBoolish(raw: string | null): boolean | null {
  if (raw === null) return null;

  const word = raw.trim().toLowerCase();
  if (TRUTHY.has(word)) return true;

  if (FALSY.has(word)) return false;

  return null;
}

export function parseScale(raw: string | null): number | "fit" | null {
  if (raw === null) return null;

  const word = raw.trim().toLowerCase();
  if (word === "fit") return "fit";

  const scale = Number(word);
  if (!Number.isFinite(scale) || scale <= 0) return null;

  return scale;
}
