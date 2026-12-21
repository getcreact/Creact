import {parseHost} from "./host.js";
import {endsComponent, isSlash, moveTo, reconsume} from "./parser-cursor.js";
import {firstDriveLetterSegment, isWindowsDriveLetter, startsWithWindowsDriveLetter} from "./path-segments.js";
import {isSpecial, pathSegments} from "./record.js";
import {inheritBasePath} from "./relative-states.js";
import {ParserState, StepResult, type UrlParser} from "./types.js";

export function fileState(parser: UrlParser, codePoint: number): StepResult {
  const url = parser.url;
  const base = parser.base;
  url.scheme = "file";
  url.host = "";
  if (isSlash(codePoint)) return moveTo(parser, ParserState.FileSlash);

  if (base === null || base.scheme !== "file") return reconsume(parser, ParserState.Path);

  url.host = base.host;

  return inheritBasePath(parser, codePoint, base, startsWithWindowsDriveLetter(parser.input, parser.pointer));
}

export function fileSlashState(parser: UrlParser, codePoint: number): StepResult {
  if (isSlash(codePoint)) return moveTo(parser, ParserState.FileHost);

  const base = parser.base;
  if (base !== null && base.scheme === "file") {
    parser.url.host = base.host;
    const driveLetter = firstDriveLetterSegment(pathSegments(base));
    if (driveLetter !== null && !startsWithWindowsDriveLetter(parser.input, parser.pointer)) pathSegments(parser.url).push(driveLetter);
  }

  return reconsume(parser, ParserState.Path);
}

function fileHost(parser: UrlParser): string | null {
  if (parser.buffer === "") return "";

  const host = parseHost(parser.buffer, !isSpecial(parser.url));

  return host === "localhost" ? "" : host;
}

export function fileHostState(parser: UrlParser, codePoint: number): StepResult {
  if (!endsComponent(codePoint, true)) {
    parser.buffer += String.fromCodePoint(codePoint);

    return StepResult.Continue;
  }
  if (parser.override === null && isWindowsDriveLetter(parser.buffer)) return reconsume(parser, ParserState.Path);

  parser.pointer--;
  const host = fileHost(parser);
  if (host === null) return StepResult.Failure;

  parser.url.host = host;
  if (parser.override !== null) return StepResult.Done;

  parser.buffer = "";

  return moveTo(parser, ParserState.PathStart);
}
