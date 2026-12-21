import {isAlphaCode, isDigitCode} from "../../reconciler/style/text-scan.js";
import {COLON, FULL_STOP, HYPHEN, PLUS_SIGN, SLASH} from "./code-points.js";
import {moveTo, nextCodePoint, reconsume} from "./parser-cursor.js";
import {defaultPort, includesCredentials, isSpecial, isSpecialScheme} from "./record.js";
import {ParserState, StepResult, type UrlParser} from "./types.js";

function lowerCaseCharacter(codePoint: number): string {
  return String.fromCharCode(codePoint >= 0x41 && codePoint <= 0x5a ? codePoint + 0x20 : codePoint);
}

function isSchemeCodePoint(codePoint: number): boolean {
  return isAlphaCode(codePoint) || isDigitCode(codePoint) || codePoint === PLUS_SIGN || codePoint === HYPHEN || codePoint === FULL_STOP;
}

export function schemeStartState(parser: UrlParser, codePoint: number): StepResult {
  if (isAlphaCode(codePoint)) {
    parser.buffer += lowerCaseCharacter(codePoint);

    return moveTo(parser, ParserState.Scheme);
  }

  return parser.override === null ? reconsume(parser, ParserState.NoScheme) : StepResult.Failure;
}

export function schemeState(parser: UrlParser, codePoint: number): StepResult {
  if (isSchemeCodePoint(codePoint)) {
    parser.buffer += lowerCaseCharacter(codePoint);

    return StepResult.Continue;
  }
  if (codePoint === COLON) return parser.override === null ? finishScheme(parser) : overrideScheme(parser);

  if (parser.override !== null) return StepResult.Failure;

  parser.buffer = "";
  parser.pointer = -1;

  return moveTo(parser, ParserState.NoScheme);
}

function schemeChangeAllowed(parser: UrlParser, scheme: string): boolean {
  const url = parser.url;
  if (isSpecial(url) !== isSpecialScheme(scheme)) return false;

  if (scheme === "file" && (includesCredentials(url) || url.port !== null)) return false;

  return !(url.scheme === "file" && url.host === "");
}

function overrideScheme(parser: UrlParser): StepResult {
  const url = parser.url;
  const scheme = parser.buffer;
  if (!schemeChangeAllowed(parser, scheme)) return StepResult.Done;

  url.scheme = scheme;
  if (url.port === defaultPort(scheme)) url.port = null;

  return StepResult.Done;
}

function finishScheme(parser: UrlParser): StepResult {
  const url = parser.url;
  url.scheme = parser.buffer;
  parser.buffer = "";
  if (url.scheme === "file") return moveTo(parser, ParserState.File);

  if (isSpecial(url)) {
    return moveTo(parser, parser.base?.scheme === url.scheme ? ParserState.SpecialRelativeOrAuthority : ParserState.SpecialAuthoritySlashes);
  }
  if (nextCodePoint(parser) === SLASH) {
    parser.pointer++;

    return moveTo(parser, ParserState.PathOrAuthority);
  }
  url.path = "";

  return moveTo(parser, ParserState.OpaquePath);
}
