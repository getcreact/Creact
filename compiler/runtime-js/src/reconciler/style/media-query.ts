import type {CrPlatformValues} from "./platform-values.js";

export type CrViewportTest = (p: CrPlatformValues) => boolean;

type CrFeatureParser = (value: string) => CrViewportTest | null;

type CrPlatformNumber = (p: CrPlatformValues) => number;

type CrPlatformWord = (p: CrPlatformValues) => string;

type CrCompare = (actual: number, limit: number) => boolean;

const FEATURE = /^\(\s*([a-z-]+)\s*:\s*([^()]+?)\s*\)$/i;

const BOOLEAN = /^\(\s*([a-z-]+)\s*\)$/i;

const NOT = /^\(\s*not\s+(\(.*\))\s*\)$/i;

const PX = /^(-?\d*\.?\d+)px$/i;

const RATIO = /^(\d*\.?\d+)\s*(?:\/\s*(\d*\.?\d+))?$/;

const RESOLUTION = /^(\d*\.?\d+)(dppx|x|dpi|dpcm)$/i;

const DPPX_PER_UNIT: Record<string, number> = {dppx: 1, x: 1, dpi: 1 / 96, dpcm: 2.54 / 96};

const AND = /\s+and\s+/i;

const EQUAL: CrCompare = (actual, limit) => actual === limit;

const AT_LEAST: CrCompare = (actual, limit) => actual >= limit;

const AT_MOST: CrCompare = (actual, limit) => actual <= limit;

function pxValue(value: string): number | null {
  const match = PX.exec(value);

  return match ? Number(match[1]) : null;
}

function pxLimit(read: CrPlatformNumber, compare: CrCompare): CrFeatureParser {
  return (value) => {
    const limit = pxValue(value);

    return limit == null ? null : (p) => compare(read(p), limit);
  };
}

function ratioValue(value: string): [number, number] | null {
  const match = RATIO.exec(value);
  if (!match) return null;

  const den = match[2] === undefined ? 1 : Number(match[2]);

  return den > 0 ? [Number(match[1]), den] : null;
}

function aspectRatio(compare: CrCompare): CrFeatureParser {
  return (value) => {
    const ratio = ratioValue(value);
    if (ratio == null) return null;

    const [num, den] = ratio;

    return (p) => compare(p.width * den, p.height * num);
  };
}

function resolution(compare: CrCompare): CrFeatureParser {
  return (value) => {
    const match = RESOLUTION.exec(value);
    if (!match) return null;

    const limit = Number(match[1]) * DPPX_PER_UNIT[match[2].toLowerCase()];

    return (p) => compare(p.deviceScale, limit);
  };
}

function oneOf(words: readonly string[], read: CrPlatformWord): CrFeatureParser {
  return (value) => {
    const word = value.toLowerCase();

    return words.includes(word) ? (p) => read(p) === word : null;
  };
}

function anyPointer(value: string): CrViewportTest | null {
  const word = value.toLowerCase();
  if (word === "none") return (p) => p.anyPointer.length === 0;

  if (word !== "fine" && word !== "coarse") return null;

  return (p) => p.anyPointer.includes(word);
}

const width: CrPlatformNumber = (p) => p.width;

const height: CrPlatformNumber = (p) => p.height;

const orientation: CrPlatformWord = (p) => (p.height >= p.width ? "portrait" : "landscape");

const reducedMotion: CrPlatformWord = (p) => (p.reducedMotion ? "reduce" : "no-preference");

const reducedTransparency: CrPlatformWord = (p) => (p.reducedTransparency ? "reduce" : "no-preference");

const forcedColors: CrPlatformWord = (p) => (p.forcedColors ? "active" : "none");

const PREFERENCE = ["no-preference", "reduce"];

const FEATURES = new Map<string, CrFeatureParser>([
  ["min-width", pxLimit(width, AT_LEAST)],
  ["max-width", pxLimit(width, AT_MOST)],
  ["min-height", pxLimit(height, AT_LEAST)],
  ["max-height", pxLimit(height, AT_MOST)],
  ["prefers-color-scheme", oneOf(["light", "dark"], (p) => p.colorScheme)],
  ["hover", oneOf(["hover", "none"], (p) => p.hover)],
  ["any-hover", oneOf(["hover", "none"], (p) => p.anyHover)],
  ["pointer", oneOf(["fine", "coarse", "none"], (p) => p.pointer)],
  ["any-pointer", anyPointer],
  ["prefers-reduced-motion", oneOf(PREFERENCE, reducedMotion)],
  ["prefers-reduced-transparency", oneOf(PREFERENCE, reducedTransparency)],
  ["prefers-contrast", oneOf(["no-preference", "more", "less", "custom"], (p) => p.contrast)],
  ["forced-colors", oneOf(["none", "active"], forcedColors)],
  ["orientation", oneOf(["portrait", "landscape"], orientation)],
  ["aspect-ratio", aspectRatio(EQUAL)],
  ["min-aspect-ratio", aspectRatio(AT_LEAST)],
  ["max-aspect-ratio", aspectRatio(AT_MOST)],
  ["resolution", resolution(EQUAL)],
  ["min-resolution", resolution(AT_LEAST)],
  ["max-resolution", resolution(AT_MOST)],
]);

const ALWAYS: CrViewportTest = () => true;

const BOOLEAN_FEATURES = new Map<string, CrViewportTest>([
  ["width", (p) => p.width > 0],
  ["height", (p) => p.height > 0],
  ["prefers-color-scheme", ALWAYS],
  ["orientation", ALWAYS],
  ["aspect-ratio", ALWAYS],
  ["resolution", ALWAYS],
  ["hover", (p) => p.hover !== "none"],
  ["any-hover", (p) => p.anyHover !== "none"],
  ["pointer", (p) => p.pointer !== "none"],
  ["any-pointer", (p) => p.anyPointer.length > 0],
  ["prefers-reduced-motion", (p) => p.reducedMotion],
  ["prefers-reduced-transparency", (p) => p.reducedTransparency],
  ["prefers-contrast", (p) => p.contrast !== "no-preference"],
  ["forced-colors", (p) => p.forcedColors],
]);

function parseFeature(text: string): CrViewportTest | null {
  const negated = NOT.exec(text);
  if (negated) {
    const inner = parseFeature(negated[1]);

    return inner && ((p) => !inner(p));
  }

  const flag = BOOLEAN.exec(text);
  if (flag) return BOOLEAN_FEATURES.get(flag[1].toLowerCase()) ?? null;

  const match = FEATURE.exec(text);
  if (!match) return null;

  const parse = FEATURES.get(match[1].toLowerCase());

  return parse ? parse(match[2]) : null;
}

export function parseMediaQuery(text: string): CrViewportTest | null {
  const tests: CrViewportTest[] = [];
  for (const part of text.trim().split(AND)) {
    const test = parseFeature(part.trim());
    if (!test) return null;

    tests.push(test);
  }

  return (p) => tests.every((test) => test(p));
}
