import {BACKSLASH, EOF, NUMBER_SIGN, QUESTION_MARK, SLASH} from "./code-points.js";
import {isSlash, moveTo, nextCodePoint, reconsume, startFragment, startQuery} from "./parser-cursor.js";
import {shortenPath} from "./path-segments.js";
import {isSpecial, pathSegments} from "./record.js";
import {ParserState, StepResult, type UrlParser, type UrlRecord} from "./types.js";

export function noSchemeState(parser: UrlParser, codePoint: number): StepResult {
  const base = parser.base;
  if (base === null) return StepResult.Failure;

  if (typeof base.path !== "string") return reconsume(parser, base.scheme === "file" ? ParserState.File : ParserState.Relative);

  if (codePoint !== NUMBER_SIGN) return StepResult.Failure;

  parser.url.scheme = base.scheme;
  parser.url.path = base.path;
  parser.url.query = base.query;
  startFragment(parser);

  return StepResult.Continue;
}

export function doubleSlashState(parser: UrlParser, codePoint: number, otherwise: ParserState): StepResult {
  if (codePoint !== SLASH || nextCodePoint(parser) !== SLASH) return reconsume(parser, otherwise);

  parser.pointer++;

  return moveTo(parser, ParserState.SpecialAuthorityIgnoreSlashes);
}

export function ignoreSlashesState(parser: UrlParser, codePoint: number): StepResult {
  return isSlash(codePoint) ? StepResult.Continue : reconsume(parser, ParserState.Authority);
}

export function pathOrAuthorityState(parser: UrlParser, codePoint: number): StepResult {
  return codePoint === SLASH ? moveTo(parser, ParserState.Authority) : reconsume(parser, ParserState.Path);
}

function copyAuthority(url: UrlRecord, from: UrlRecord): void {
  url.username = from.username;
  url.password = from.password;
  url.host = from.host;
  url.port = from.port;
}

export function inheritBasePath(parser: UrlParser, codePoint: number, base: UrlRecord, restartPath: boolean): StepResult {
  const url = parser.url;
  url.path = pathSegments(base).slice();
  url.query = base.query;
  if (codePoint === QUESTION_MARK) {
    startQuery(parser);
  } else if (codePoint === NUMBER_SIGN) {
    startFragment(parser);
  } else if (codePoint !== EOF) {
    url.query = null;
    if (restartPath) url.path = [];
    else shortenPath(url);

    return reconsume(parser, ParserState.Path);
  }

  return StepResult.Continue;
}

export function relativeState(parser: UrlParser, codePoint: number): StepResult {
  const base = parser.base;
  if (base === null) return StepResult.Failure;

  parser.url.scheme = base.scheme;
  if (codePoint === SLASH || (isSpecial(parser.url) && codePoint === BACKSLASH)) return moveTo(parser, ParserState.RelativeSlash);

  copyAuthority(parser.url, base);

  return inheritBasePath(parser, codePoint, base, false);
}

export function relativeSlashState(parser: UrlParser, codePoint: number): StepResult {
  if (isSpecial(parser.url) && isSlash(codePoint)) return moveTo(parser, ParserState.SpecialAuthorityIgnoreSlashes);

  if (codePoint === SLASH) return moveTo(parser, ParserState.Authority);

  if (parser.base !== null) copyAuthority(parser.url, parser.base);

  return reconsume(parser, ParserState.Path);
}
