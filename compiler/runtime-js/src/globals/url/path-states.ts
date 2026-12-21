import {BACKSLASH, EOF, NUMBER_SIGN, QUESTION_MARK, SLASH, SPACE} from "./code-points.js";
import {isSlash, nextCodePoint, startFragment, startQuery} from "./parser-cursor.js";
import {isDoubleDotSegment, isSingleDotSegment, isWindowsDriveLetter, shortenPath} from "./path-segments.js";
import {C0_CONTROL_SET, encodeString, FRAGMENT_SET, PATH_SET, percentEncode, QUERY_SET, SPECIAL_QUERY_SET} from "./percent.js";
import {isSpecial, pathSegments} from "./record.js";
import {ParserState, StepResult, type UrlParser} from "./types.js";

export function pathStartState(parser: UrlParser, codePoint: number): StepResult {
  const url = parser.url;
  if (isSpecial(url)) {
    parser.state = ParserState.Path;
    if (!isSlash(codePoint)) parser.pointer--;
  } else if (parser.override === null && codePoint === QUESTION_MARK) {
    startQuery(parser);
  } else if (parser.override === null && codePoint === NUMBER_SIGN) {
    startFragment(parser);
  } else if (codePoint !== EOF) {
    parser.state = ParserState.Path;
    if (codePoint !== SLASH) parser.pointer--;
  } else if (parser.override !== null && url.host === null) {
    pathSegments(url).push("");
  }

  return StepResult.Continue;
}

function pushSegment(parser: UrlParser, endsWithSlash: boolean): void {
  const url = parser.url;
  const path = pathSegments(url);
  const segment = parser.buffer;
  if (isDoubleDotSegment(segment)) {
    shortenPath(url);
    if (!endsWithSlash) path.push("");
  } else if (isSingleDotSegment(segment)) {
    if (!endsWithSlash) path.push("");
  } else if (url.scheme === "file" && path.length === 0 && isWindowsDriveLetter(segment)) {
    path.push(`${segment[0]}:`);
  } else {
    path.push(segment);
  }
  parser.buffer = "";
}

export function pathState(parser: UrlParser, codePoint: number): StepResult {
  const endsWithSlash = codePoint === SLASH || (isSpecial(parser.url) && codePoint === BACKSLASH);
  const endsWithQueryOrFragment = parser.override === null && (codePoint === QUESTION_MARK || codePoint === NUMBER_SIGN);
  if (codePoint !== EOF && !endsWithSlash && !endsWithQueryOrFragment) {
    parser.buffer += percentEncode(codePoint, PATH_SET);

    return StepResult.Continue;
  }
  pushSegment(parser, endsWithSlash);
  if (codePoint === QUESTION_MARK) startQuery(parser);
  else if (codePoint === NUMBER_SIGN) startFragment(parser);

  return StepResult.Continue;
}

export function opaquePathState(parser: UrlParser, codePoint: number): StepResult {
  if (codePoint === QUESTION_MARK) {
    startQuery(parser);
  } else if (codePoint === NUMBER_SIGN) {
    startFragment(parser);
  } else if (codePoint === SPACE) {
    const next = nextCodePoint(parser);
    parser.url.path += next === QUESTION_MARK || next === NUMBER_SIGN ? "%20" : " ";
  } else if (codePoint !== EOF) {
    parser.url.path += percentEncode(codePoint, C0_CONTROL_SET);
  }

  return StepResult.Continue;
}

export function queryState(parser: UrlParser, codePoint: number): StepResult {
  const url = parser.url;
  if (codePoint !== EOF && (parser.override !== null || codePoint !== NUMBER_SIGN)) {
    parser.buffer += String.fromCodePoint(codePoint);

    return StepResult.Continue;
  }
  url.query = (url.query ?? "") + encodeString(parser.buffer, isSpecial(url) ? SPECIAL_QUERY_SET : QUERY_SET);
  parser.buffer = "";
  if (codePoint === NUMBER_SIGN) startFragment(parser);

  return StepResult.Continue;
}

export function fragmentState(parser: UrlParser, codePoint: number): StepResult {
  if (codePoint !== EOF) parser.url.fragment += percentEncode(codePoint, FRAGMENT_SET);

  return StepResult.Continue;
}
