import {asObject} from "../values/lcss.js";
import {coerceLength} from "../values/length-coercion.js";
import {parseColorText} from "../values/declaration-parser.js";
import {objectPositionText} from "../values/position.js";
import {stringifyToken, stringifyTokenList, stripWhitespaceTokens} from "../values/tokens.js";
import {dropUnrecognized, serializedEmitter, setNumericOrString, valueEmitter} from "./support.js";
import type {CrTokenEmitter} from "./types.js";
import type {CrCoercedLength, CrEmitContext} from "../types.js";

type CrTokens = readonly unknown[];

const OBJECT_FIT_KEYWORDS: ReadonlySet<string> = new Set(["fill", "contain", "cover", "none", "scale-down"]);

const ISOLATION_KEYWORDS: ReadonlySet<string> = new Set(["auto", "isolate"]);

const OVERSCROLL_KEYWORDS: ReadonlySet<string> = new Set(["auto", "contain", "none"]);

const SCROLLBAR_WIDTH_KEYWORDS: ReadonlySet<string> = new Set(["auto", "thin", "none"]);

const SCROLL_BEHAVIOR_KEYWORDS: ReadonlySet<string> = new Set(["auto", "smooth"]);

function tokenWords(tokens: CrTokens): string[] {
  return stringifyTokenList(tokens)?.split(" ").filter(Boolean) ?? [];
}

function nonEmptyTokenText(tokens: CrTokens): string | null {
  return stringifyTokenList(tokens) || null;
}

function tokenKeywordIn(keywords: ReadonlySet<string>): (tokens: CrTokens) => string | null {
  return (tokens) => {
    const text = stringifyTokenList(tokens);

    return text != null && keywords.has(text) ? text : null;
  };
}

function tokenLength(context: CrEmitContext, token: unknown): CrCoercedLength {
  if (asObject(token)?.type === "length") return coerceLength(token, context.conv);

  const text = stringifyToken(token);
  if (text === "auto") return {ok: true, value: "auto"};

  if (text === "0") return {ok: true, value: 0};

  return {ok: false, reason: `unrecognized length ${text ?? "?"}`};
}

function tokenLengthEmitter(key: string): CrTokenEmitter {
  return (context, property, tokens) => {
    const meaningful = stripWhitespaceTokens(tokens);
    if (meaningful.length !== 1) {
      context.drop("unsupported-value", `${property}: complex value`);

      return;
    }

    setNumericOrString(context, key, tokenLength(context, meaningful[0]));
  };
}

function isLineCount(value: number): boolean {
  return Number.isInteger(value) && value >= 1;
}

function lineClampValue(tokens: CrTokens): number | "none" | null {
  const meaningful = stripWhitespaceTokens(tokens);
  if (meaningful.length !== 1) return null;

  const inner = asObject(asObject(meaningful[0])?.value);
  if (inner?.type === "number" && typeof inner.value === "number") {
    return isLineCount(inner.value) ? inner.value : null;
  }

  return stringifyTokenList(meaningful) === "none" ? "none" : null;
}

function scrollbarColorText(tokens: CrTokens): string | null {
  const words = tokenWords(tokens);
  if (words.length === 1 && words[0] === "auto") return "auto";

  const colors = words.map((word) => parseColorText(word));

  return words.length === 2 && colors.every((color) => color != null) ? colors.join(" ") : null;
}

function overscrollAxes(tokens: CrTokens): [string, string] | null {
  const [x, y = x, ...rest] = tokenWords(tokens);
  if (x === undefined || y === undefined || rest.length > 0) return null;

  return OVERSCROLL_KEYWORDS.has(x) && OVERSCROLL_KEYWORDS.has(y) ? [x, y] : null;
}

function emitOverscrollBehavior(context: CrEmitContext, property: string, tokens: CrTokens): void {
  const axes = overscrollAxes(tokens);
  if (axes === null) {
    dropUnrecognized(context, property);

    return;
  }

  [context.out.overscrollBehaviorX, context.out.overscrollBehaviorY] = axes;
}

const emitLineClamp = valueEmitter("lineClamp", lineClampValue);

const readOverscrollKeyword = tokenKeywordIn(OVERSCROLL_KEYWORDS);

export const CUSTOM_TOKEN_EMITTERS: Readonly<Record<string, CrTokenEmitter>> = {
  "text-underline-offset": tokenLengthEmitter("textUnderlineOffset"),
  "outline-offset": tokenLengthEmitter("outlineOffset"),
  "object-position": serializedEmitter("objectPosition", (tokens: CrTokens, context) => objectPositionText(stripWhitespaceTokens(tokens), context.conv)),
  "object-fit": valueEmitter("objectFit", tokenKeywordIn(OBJECT_FIT_KEYWORDS)),
  "line-clamp": emitLineClamp,
  "-webkit-line-clamp": emitLineClamp,
  "touch-action": valueEmitter("touchAction", nonEmptyTokenText),
  "overscroll-behavior": emitOverscrollBehavior,
  "overscroll-behavior-x": valueEmitter("overscrollBehaviorX", readOverscrollKeyword),
  "overscroll-behavior-y": valueEmitter("overscrollBehaviorY", readOverscrollKeyword),
  "scrollbar-width": valueEmitter("scrollbarWidth", tokenKeywordIn(SCROLLBAR_WIDTH_KEYWORDS)),
  "scrollbar-color": valueEmitter("scrollbarColor", scrollbarColorText),
  "scrollbar-gutter": valueEmitter("scrollbarGutter", nonEmptyTokenText),
  "scroll-behavior": valueEmitter("scrollBehavior", tokenKeywordIn(SCROLL_BEHAVIOR_KEYWORDS)),
  isolation: valueEmitter("isolation", tokenKeywordIn(ISOLATION_KEYWORDS)),
  contain: valueEmitter("contain", nonEmptyTokenText),
  "will-change": valueEmitter("willChange", nonEmptyTokenText),
};
