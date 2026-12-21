import {authorityState, hostState, portState} from "./authority-states.js";
import {fileHostState, fileSlashState, fileState} from "./file-states.js";
import {currentCodePoint} from "./parser-cursor.js";
import {fragmentState, opaquePathState, pathStartState, pathState, queryState} from "./path-states.js";
import {codePoints} from "./code-points.js";
import {createUrlRecord} from "./record.js";
import {doubleSlashState, ignoreSlashesState, noSchemeState, pathOrAuthorityState, relativeSlashState, relativeState} from "./relative-states.js";
import {schemeStartState, schemeState} from "./scheme-states.js";
import {ParserState, type StateOverride, StepResult, type UrlParser, type UrlRecord} from "./types.js";

function step(parser: UrlParser, codePoint: number): StepResult {
  switch (parser.state) {
    case ParserState.SchemeStart:
      return schemeStartState(parser, codePoint);
    case ParserState.Scheme:
      return schemeState(parser, codePoint);
    case ParserState.NoScheme:
      return noSchemeState(parser, codePoint);
    case ParserState.SpecialRelativeOrAuthority:
      return doubleSlashState(parser, codePoint, ParserState.Relative);
    case ParserState.PathOrAuthority:
      return pathOrAuthorityState(parser, codePoint);
    case ParserState.Relative:
      return relativeState(parser, codePoint);
    case ParserState.RelativeSlash:
      return relativeSlashState(parser, codePoint);
    case ParserState.SpecialAuthoritySlashes:
      return doubleSlashState(parser, codePoint, ParserState.SpecialAuthorityIgnoreSlashes);
    case ParserState.SpecialAuthorityIgnoreSlashes:
      return ignoreSlashesState(parser, codePoint);
    case ParserState.Authority:
      return authorityState(parser, codePoint);
    case ParserState.Host:
    case ParserState.Hostname:
      return hostState(parser, codePoint);
    case ParserState.Port:
      return portState(parser, codePoint);
    case ParserState.File:
      return fileState(parser, codePoint);
    case ParserState.FileSlash:
      return fileSlashState(parser, codePoint);
    case ParserState.FileHost:
      return fileHostState(parser, codePoint);
    case ParserState.PathStart:
      return pathStartState(parser, codePoint);
    case ParserState.Path:
      return pathState(parser, codePoint);
    case ParserState.OpaquePath:
      return opaquePathState(parser, codePoint);
    case ParserState.Query:
      return queryState(parser, codePoint);
    case ParserState.Fragment:
      return fragmentState(parser, codePoint);
  }
}

function run(parser: UrlParser): boolean {
  for (;;) {
    const result = step(parser, currentCodePoint(parser));
    if (result !== StepResult.Continue) return result === StepResult.Done;

    if (parser.pointer >= parser.input.length) return true;

    parser.pointer++;
  }
}

function createParser(input: string, url: UrlRecord, base: UrlRecord | null, override: StateOverride | null): UrlParser {
  return {
    input: codePoints(input),
    url,
    base,
    override,
    state: override ?? ParserState.SchemeStart,
    pointer: 0,
    buffer: "",
    atSignSeen: false,
    insideBrackets: false,
    passwordTokenSeen: false,
  };
}

function removeTabAndNewline(input: string): string {
  return input.replace(/[\t\n\r]/g, "");
}

function trimControlAndSpace(input: string): string {
  let start = 0;
  let end = input.length;
  while (start < end && input.charCodeAt(start) <= 0x20) start++;
  while (end > start && input.charCodeAt(end - 1) <= 0x20) end--;

  return input.slice(start, end);
}

export function basicParse(input: string, base: UrlRecord | null): UrlRecord | null {
  const url = createUrlRecord();

  return run(createParser(removeTabAndNewline(trimControlAndSpace(input)), url, base, null)) ? url : null;
}

export function parseInto(input: string, url: UrlRecord, override: StateOverride): void {
  run(createParser(removeTabAndNewline(input), url, null, override));
}
