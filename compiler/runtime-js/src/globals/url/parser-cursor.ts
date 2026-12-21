import {BACKSLASH, EOF, NUMBER_SIGN, QUESTION_MARK, SLASH} from "./code-points.js";
import {ParserState, StepResult, type UrlParser} from "./types.js";

export function currentCodePoint(parser: UrlParser): number {
  return parser.pointer < parser.input.length ? parser.input[parser.pointer] : EOF;
}

export function nextCodePoint(parser: UrlParser): number {
  return parser.pointer + 1 < parser.input.length ? parser.input[parser.pointer + 1] : EOF;
}

export function reconsume(parser: UrlParser, state: ParserState): StepResult {
  parser.state = state;
  parser.pointer--;

  return StepResult.Continue;
}

export function moveTo(parser: UrlParser, state: ParserState): StepResult {
  parser.state = state;

  return StepResult.Continue;
}

export function startQuery(parser: UrlParser): void {
  parser.url.query = "";
  parser.state = ParserState.Query;
}

export function startFragment(parser: UrlParser): void {
  parser.url.fragment = "";
  parser.state = ParserState.Fragment;
}

export function endsComponent(codePoint: number, special: boolean): boolean {
  return codePoint === EOF || codePoint === SLASH || codePoint === QUESTION_MARK || codePoint === NUMBER_SIGN || (special && codePoint === BACKSLASH);
}

export function isSlash(codePoint: number): boolean {
  return codePoint === SLASH || codePoint === BACKSLASH;
}
