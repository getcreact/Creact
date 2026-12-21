import {CrURL} from "../url.js";
import {locationHref} from "../webidl/location.js";

const SCHEME = /^[a-zA-Z][a-zA-Z0-9+.-]*:/;

export default function resolveUrl(input: unknown): CrURL {
  const text = String(input);
  const base = locationHref();
  if (base === undefined && !SCHEME.test(text.trim())) {
    throw new TypeError(`fetch: relative URL needs a base ("${text}"; globalThis.location.href is not set)`);
  }

  try {
    return new CrURL(text, base);
  } catch {
    throw new TypeError(`Failed to parse URL from ${text}`);
  }
}
