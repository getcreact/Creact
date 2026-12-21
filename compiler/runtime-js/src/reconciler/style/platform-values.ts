import type {CrColorScheme, CrViewportDims} from "./types.js";
import {currentViewportVersion, deviceScaleOf, getViewport, viewportColorScheme} from "./viewport.js";

const POINTERS = ["fine", "coarse", "none"] as const;

const HOVERS = ["hover", "none"] as const;

const CONTRASTS = ["no-preference", "more", "less", "custom"] as const;

type CrPointerKind = (typeof POINTERS)[number];

type CrPointerDevice = Exclude<CrPointerKind, "none">;

type CrHoverKind = (typeof HOVERS)[number];

type CrContrast = (typeof CONTRASTS)[number];

export interface CrSafeArea {
  readonly top: number;
  readonly right: number;
  readonly bottom: number;
  readonly left: number;
}

export interface CrSystemColors {
  readonly canvas: string | null;
  readonly canvasText: string | null;
  readonly highlight: string | null;
  readonly highlightText: string | null;
  readonly linkText: string | null;
  readonly grayText: string | null;
  readonly buttonFace: string | null;
  readonly buttonText: string | null;
}

export interface CrPlatformValues {
  readonly width: number;
  readonly height: number;
  readonly colorScheme: CrColorScheme;
  readonly pointer: CrPointerKind;
  readonly hover: CrHoverKind;
  readonly anyPointer: readonly CrPointerDevice[];
  readonly anyHover: CrHoverKind;
  readonly contrast: CrContrast;
  readonly forcedColors: boolean;
  readonly reducedMotion: boolean;
  readonly reducedTransparency: boolean;
  readonly deviceScale: number;
  readonly safeArea: CrSafeArea;
  readonly softKeyboardInset: number;
  readonly accent: string | null;
  readonly accentText: string | null;
  readonly systemColors: CrSystemColors;
}

const ZERO_INSETS: CrSafeArea = Object.freeze({top: 0, right: 0, bottom: 0, left: 0});

let cachedFrom: CrViewportDims | null = null;

let cached: CrPlatformValues | null = null;

let cachedVersion = -1;

function wordOf<T extends string>(raw: unknown, words: readonly T[], fallback: T): T {
  return words.find((word) => word === raw) ?? fallback;
}

function isPointerDevice(word: unknown): word is CrPointerDevice {
  return word === "fine" || word === "coarse";
}

function anyPointerOf(raw: unknown, primary: CrPointerKind): CrPointerDevice[] {
  if (Array.isArray(raw)) return raw.filter(isPointerDevice);

  return isPointerDevice(primary) ? [primary] : [];
}

function finiteOr(raw: unknown, fallback: number): number {
  return typeof raw === "number" && Number.isFinite(raw) ? raw : fallback;
}

function safeAreaOf(raw: unknown): CrSafeArea {
  if (raw === null || typeof raw !== "object") return ZERO_INSETS;

  const fields = raw as Record<string, unknown>;

  return {
    top: finiteOr(fields.top, 0),
    right: finiteOr(fields.right, 0),
    bottom: finiteOr(fields.bottom, 0),
    left: finiteOr(fields.left, 0),
  };
}

function colorOf(raw: unknown): string | null {
  return typeof raw === "string" && raw.length > 0 ? raw : null;
}

function systemColorsOf(raw: unknown): CrSystemColors {
  const fields = raw !== null && typeof raw === "object" ? (raw as Record<string, unknown>) : {};

  return {
    canvas: colorOf(fields.canvas),
    canvasText: colorOf(fields.canvasText),
    highlight: colorOf(fields.highlight),
    highlightText: colorOf(fields.highlightText),
    linkText: colorOf(fields.linkText),
    grayText: colorOf(fields.grayText),
    buttonFace: colorOf(fields.buttonFace),
    buttonText: colorOf(fields.buttonText),
  };
}

export function platformValuesOf(viewport: CrViewportDims): CrPlatformValues {
  const pointer = wordOf(viewport.pointer, POINTERS, "fine");
  const hover = wordOf(viewport.hover, HOVERS, pointer === "fine" ? "hover" : "none");
  const anyPointer = anyPointerOf(viewport.anyPointer, pointer);

  return {
    width: viewport.width,
    height: viewport.height,
    colorScheme: viewportColorScheme(viewport),
    pointer,
    hover,
    anyPointer,
    anyHover: wordOf(viewport.anyHover, HOVERS, anyPointer.includes("fine") ? "hover" : hover),
    contrast: wordOf(viewport.contrast, CONTRASTS, "no-preference"),
    forcedColors: viewport.forcedColors === true,
    reducedMotion: viewport.reducedMotion === true,
    reducedTransparency: viewport.reducedTransparency === true,
    deviceScale: deviceScaleOf(viewport),
    safeArea: safeAreaOf(viewport.safeArea),
    softKeyboardInset: Math.max(0, finiteOr(viewport.softKeyboardInset, 0)),
    accent: colorOf(viewport.accent),
    accentText: colorOf(viewport.accentText),
    systemColors: systemColorsOf(viewport.systemColors),
  };
}

function isCurrentFor(values: CrPlatformValues, viewport: CrViewportDims): boolean {
  return (
    cachedVersion === currentViewportVersion() &&
    cachedFrom === viewport &&
    values.width === viewport.width &&
    values.height === viewport.height &&
    values.colorScheme === viewportColorScheme(viewport)
  );
}

export function platformValues(): CrPlatformValues {
  const viewport = getViewport();
  if (cached === null || !isCurrentFor(cached, viewport)) {
    cached = platformValuesOf(viewport);
    cachedFrom = viewport;
    cachedVersion = currentViewportVersion();
  }

  return cached;
}
