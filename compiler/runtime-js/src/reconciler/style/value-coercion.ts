import resolveCalc from "./calc.js";
import {mixedCalcText} from "./calc-arithmetic.js";
import {PX_RE, parsePx, resolveClamp, resolveMinMax, VIEWPORT_UNIT_RE} from "./css-lengths.js";
import {LAYOUT_LENGTH_PROPS, NUMBER_ONLY_PROPS, NUMERIC_PROPS} from "./length-props.js";
import {isAlphaCode, startsWithFnCall} from "./text-scan.js";
import {containsVarCall, substituteVars} from "./vars.js";

const UNSUPPORTED_FUNCS = ["url(", "matrix3d(", "translate3d(", "rotate3d(", "scale3d(", "perspective("] as const;

const AUTO_RE = /^\s*auto\s*$/;

const PERCENT_RE = /^\s*-?\d+(?:\.\d+)?%\s*$/;

const EM_RE = /^\s*(-?\d+(?:\.\d+)?)\s*em\s*$/i;

function hasUpperAscii(value: string): boolean {
  for (let i = 0; i < value.length; i++) {
    const c = value.charCodeAt(i);
    if (c >= 65 && c <= 90) return true;
  }

  return false;
}

function callsFunction(lower: string, name: string): boolean {
  for (let index = lower.indexOf(name); index >= 0; index = lower.indexOf(name, index + name.length)) {
    if (index === 0 || !isAlphaCode(lower.charCodeAt(index - 1))) return true;
  }

  return false;
}

function isUnsupportedShape(value: string): boolean {
  if (value.indexOf("(") < 0) return false;

  const lower = hasUpperAscii(value) ? value.toLowerCase() : value;

  return UNSUPPORTED_FUNCS.some((name) => callsFunction(lower, name));
}

function coerceNumberOnly(value: string): number | undefined {
  const text = value.trim();
  const percent = text.endsWith("%");
  const digits = percent ? text.slice(0, -1) : text;
  const number = Number(digits);
  if (digits.length === 0 || !Number.isFinite(number)) return undefined;

  return percent ? number / 100 : number;
}

const propsWarnedAboutCalc = new Set<string>();

export function resetCalcWarnings(): void {
  propsWarnedAboutCalc.clear();
}

function warnUnresolvedCalc(key: string, value: string): void {
  if (propsWarnedAboutCalc.has(key)) return;

  propsWarnedAboutCalc.add(key);
  console.warn(`creact: ${key}: "${value}" mixes units the host cannot resolve to a number, so it is dropped`);
}

function coerceCalc(key: string, value: string): unknown {
  const result = resolveCalc(value, {emAsPercent: key === "fontSize"});
  if (result == null) return undefined;

  if (result.kind === "num" && NUMBER_ONLY_PROPS.has(key)) return result.v;

  const numeric = NUMERIC_PROPS.has(key);
  if (result.kind === "num") return numeric ? result.v : `${result.v}`;

  if (result.kind === "px") return numeric ? result.v : `${result.v}px`;

  if (result.kind === "pct") return `${result.v}%`;

  if (result.kind === "mix" && (!numeric || LAYOUT_LENGTH_PROPS.has(key))) {
    return mixedCalcText(result.pct, result.px);
  }

  if (!numeric && result.kind === "expr") return result.s;

  warnUnresolvedCalc(key, value);

  return undefined;
}

function coerceNumericValue(value: string): unknown {
  const px = parsePx(value);
  if (px != null) return px;

  if (AUTO_RE.test(value) || PERCENT_RE.test(value)) return value.trim();

  return undefined;
}

function coerceFontSizeValue(value: string): unknown {
  const em = EM_RE.exec(value);
  if (em) return `${Number(em[1]) * 100}%`;

  return coerceNumericValue(value);
}

const COMPARISON_FNS = ["min", "max", "clamp"] as const;

function isLiveLayoutLength(key: string, text: string): boolean {
  if (key === "fontSize" || !LAYOUT_LENGTH_PROPS.has(key)) return false;

  if (COMPARISON_FNS.some((fn) => startsWithFnCall(text, fn))) return true;

  return VIEWPORT_UNIT_RE.test(text) && (PX_RE.test(text) || startsWithFnCall(text, "calc"));
}

export default function coerceCssValue(key: string, value: string): unknown {
  const text = containsVarCall(value) ? substituteVars(value) : value;
  if (text == null) return undefined;

  if (isLiveLayoutLength(key, text)) return text.trim();

  if (text.includes("(")) {
    if (startsWithFnCall(text, "calc")) return coerceCalc(key, text);

    if (startsWithFnCall(text, "clamp")) return resolveClamp(text) ?? undefined;

    if (startsWithFnCall(text, "min")) return resolveMinMax(text, "min") ?? undefined;

    if (startsWithFnCall(text, "max")) return resolveMinMax(text, "max") ?? undefined;
  }

  if (isUnsupportedShape(text)) return undefined;

  if (NUMBER_ONLY_PROPS.has(key)) return coerceNumberOnly(text);

  if (key === "fontSize") return coerceFontSizeValue(text);

  if (NUMERIC_PROPS.has(key)) return coerceNumericValue(text);

  return text;
}
