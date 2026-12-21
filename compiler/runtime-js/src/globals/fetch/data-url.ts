import {crAtob} from "../base64.js";
import {latin1Decode} from "../encoding/decoders.js";
import {ASCII_WHITESPACE} from "../encoding/ascii-whitespace.js";
import {percentDecodeBytes} from "../url/percent.js";
import {withoutFragment} from "../webidl/location.js";

const BASE64_SUFFIX = /;[\x20]*base64$/i;

const MIME_TYPE = /^([^\s/;]+\/[^\s/;]+)(.*)$/;

const FALLBACK_MIME_TYPE = "text/plain;charset=US-ASCII";

interface CrDataUrl {
  readonly type: string;
  readonly bytes: Uint8Array;
}

function base64Decode(bytes: Uint8Array): Uint8Array | null {
  try {
    return Uint8Array.from(crAtob(latin1Decode(bytes)), (character) => character.charCodeAt(0));
  } catch {
    return null;
  }
}

function serializedMimeType(type: string): string {
  const match = MIME_TYPE.exec(type);
  if (!match) return FALLBACK_MIME_TYPE;

  const [, essence = "", parameters = ""] = match;

  return `${essence.toLowerCase()}${parameters}`;
}

export default function decodeDataUrl(href: string): CrDataUrl | null {
  const input = withoutFragment(href).slice("data:".length);
  const comma = input.indexOf(",");
  if (comma < 0) return null;

  let type = input.slice(0, comma).replace(ASCII_WHITESPACE, "");
  let bytes: Uint8Array | null = percentDecodeBytes(input.slice(comma + 1));
  if (BASE64_SUFFIX.test(type)) {
    type = type.replace(BASE64_SUFFIX, "");
    bytes = base64Decode(bytes);
    if (!bytes) return null;
  }

  if (type.startsWith(";")) type = `text/plain${type}`;

  return {type: serializedMimeType(type), bytes};
}
