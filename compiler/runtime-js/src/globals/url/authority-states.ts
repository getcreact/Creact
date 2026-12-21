import {isDigitCode} from "../../reconciler/style/text-scan.js";
import {AT_SIGN, COLON, codePoints, LEFT_BRACKET, RIGHT_BRACKET} from "./code-points.js";
import {parseHost} from "./host.js";
import {endsComponent, moveTo, reconsume} from "./parser-cursor.js";
import {percentEncode, USERINFO_SET} from "./percent.js";
import {defaultPort, includesCredentials, isSpecial} from "./record.js";
import {ParserState, StepResult, type UrlParser} from "./types.js";

const MAX_PORT = 65535;

function appendUserinfo(parser: UrlParser): void {
  for (const codePoint of codePoints(parser.buffer)) {
    if (codePoint === COLON && !parser.passwordTokenSeen) {
      parser.passwordTokenSeen = true;
      continue;
    }
    const encoded = percentEncode(codePoint, USERINFO_SET);
    if (parser.passwordTokenSeen) parser.url.password += encoded;
    else parser.url.username += encoded;
  }
}

export function authorityState(parser: UrlParser, codePoint: number): StepResult {
  if (codePoint === AT_SIGN) {
    if (parser.atSignSeen) parser.buffer = `%40${parser.buffer}`;
    parser.atSignSeen = true;
    appendUserinfo(parser);
    parser.buffer = "";

    return StepResult.Continue;
  }
  if (!endsComponent(codePoint, isSpecial(parser.url))) {
    parser.buffer += String.fromCodePoint(codePoint);

    return StepResult.Continue;
  }
  if (parser.atSignSeen && parser.buffer === "") return StepResult.Failure;

  parser.pointer -= codePoints(parser.buffer).length + 1;
  parser.buffer = "";

  return moveTo(parser, ParserState.Host);
}

function commitHost(parser: UrlParser, next: ParserState): StepResult {
  const host = parseHost(parser.buffer, !isSpecial(parser.url));
  if (host === null) return StepResult.Failure;

  parser.url.host = host;
  parser.buffer = "";

  return moveTo(parser, next);
}

function finishHost(parser: UrlParser): StepResult {
  const url = parser.url;
  parser.pointer--;
  if (isSpecial(url) && parser.buffer === "") return StepResult.Failure;

  if (parser.override !== null && parser.buffer === "" && (includesCredentials(url) || url.port !== null)) return StepResult.Failure;

  const result = commitHost(parser, ParserState.PathStart);

  return result === StepResult.Continue && parser.override !== null ? StepResult.Done : result;
}

export function hostState(parser: UrlParser, codePoint: number): StepResult {
  if (parser.override !== null && parser.url.scheme === "file") return reconsume(parser, ParserState.FileHost);

  if (codePoint === COLON && !parser.insideBrackets) {
    if (parser.buffer === "" || parser.override === ParserState.Hostname) return StepResult.Failure;

    return commitHost(parser, ParserState.Port);
  }
  if (endsComponent(codePoint, isSpecial(parser.url))) return finishHost(parser);

  if (codePoint === LEFT_BRACKET) parser.insideBrackets = true;
  else if (codePoint === RIGHT_BRACKET) parser.insideBrackets = false;
  parser.buffer += String.fromCodePoint(codePoint);

  return StepResult.Continue;
}

export function portState(parser: UrlParser, codePoint: number): StepResult {
  const url = parser.url;
  if (isDigitCode(codePoint)) {
    parser.buffer += String.fromCharCode(codePoint);

    return StepResult.Continue;
  }
  if (!endsComponent(codePoint, isSpecial(url)) && parser.override === null) return StepResult.Failure;

  if (parser.buffer !== "") {
    const port = parseInt(parser.buffer, 10);
    if (port > MAX_PORT) return StepResult.Failure;

    url.port = port === defaultPort(url.scheme) ? null : port;
    parser.buffer = "";
    if (parser.override !== null) return StepResult.Done;
  }
  if (parser.override !== null) return StepResult.Failure;

  return reconsume(parser, ParserState.PathStart);
}
