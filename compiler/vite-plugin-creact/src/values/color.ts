import {labToSrgb, lchToSrgb, oklabToSrgb, oklchToSrgb, predefinedRgbToSrgb, xyzToSrgb} from "./color-convert.js";
import {asObject, typeTag} from "./lcss.js";
import type {CrRgbaColor} from "../types.js";
import type {CrNode, CrSrgbTriple} from "./types.js";

function channel(value: unknown): number {
  return typeof value === "number" && Number.isFinite(value) ? value : 0;
}

function percentChannel(value: unknown): number {
  return channel(value) / 100;
}

function alphaOrOpaque(value: unknown): number {
  if (typeof value !== "number") return 1;

  return Number.isNaN(value) ? 0 : value;
}

function clampByte(value: number): number {
  if (!Number.isFinite(value)) return 0;

  return Math.max(0, Math.min(255, Math.round(value)));
}

export function clampUnit(value: number): number {
  if (!Number.isFinite(value)) return 0;

  return Math.max(0, Math.min(1, value));
}

function hexByte(value: number): string {
  return clampByte(value).toString(16).padStart(2, "0");
}

function rgbaToHex(rgba: CrRgbaColor): string {
  const base = `#${hexByte(rgba.r)}${hexByte(rgba.g)}${hexByte(rgba.b)}`;
  if (rgba.a >= 1) return base;

  return `${base}${hexByte(clampUnit(rgba.a) * 255)}`;
}

export function lcssColorToHex(color: unknown): string | null {
  const node = asObject(color);
  if (node == null) return null;

  if (node.type === "currentcolor") return "currentColor";

  const rgba = lcssColorToRgba(node);

  return rgba == null ? null : rgbaToHex(rgba);
}

function lcssColorToRgba(color: CrNode): CrRgbaColor | null {
  const type = color.type;
  if (type === "rgb") {
    return {
      r: channel(color.r),
      g: channel(color.g),
      b: channel(color.b),
      a: alphaOrOpaque(color.alpha),
    };
  }

  if (type === "hsl") {
    const rgb = hslToRgb(channel(color.h), percentChannel(color.s), percentChannel(color.l));

    return {...rgb, a: alphaOrOpaque(color.alpha)};
  }

  if (type === "hwb") {
    const rgb = hwbToRgb(channel(color.h), percentChannel(color.w), percentChannel(color.b));

    return {...rgb, a: alphaOrOpaque(color.alpha)};
  }

  if (type === "currentcolor") return null;

  return wideGamutToRgba(color);
}

function srgbTripleToRgba(triple: CrSrgbTriple, alpha: unknown): CrRgbaColor {
  return {
    r: triple[0] * 255,
    g: triple[1] * 255,
    b: triple[2] * 255,
    a: alphaOrOpaque(alpha),
  };
}

function wideGamutToRgba(color: CrNode): CrRgbaColor | null {
  const type = typeTag(color);

  if (type === "lab" || type === "oklab") {
    const [l, a, b] = [channel(color.l), channel(color.a), channel(color.b)];
    const srgb = type === "lab" ? labToSrgb(l, a, b) : oklabToSrgb(l, a, b);

    return srgbTripleToRgba(srgb, color.alpha);
  }

  if (type === "lch" || type === "oklch") {
    const [l, chroma, hue] = [channel(color.l), channel(color.c), channel(color.h)];
    const srgb = type === "lch" ? lchToSrgb(l, chroma, hue) : oklchToSrgb(l, chroma, hue);

    return srgbTripleToRgba(srgb, color.alpha);
  }

  const srgb = "r" in color ? predefinedRgbToSrgb(type, channel(color.r), channel(color.g), channel(color.b)) : xyzToSrgb(type, channel(color.x), channel(color.y), channel(color.z));

  return srgb == null ? null : srgbTripleToRgba(srgb, color.alpha);
}

type CrRgbColor = Omit<CrRgbaColor, "a">;

function hueSectorChannels(sector: number, chroma: number, second: number): CrSrgbTriple {
  switch (Math.min(Math.floor(sector), 5)) {
    case 0:
      return [chroma, second, 0];
    case 1:
      return [second, chroma, 0];
    case 2:
      return [0, chroma, second];
    case 3:
      return [0, second, chroma];
    case 4:
      return [second, 0, chroma];
    default:
      return [chroma, 0, second];
  }
}

function hslToRgb(hue: number, saturation: number, lightness: number): CrRgbColor {
  const clampedSaturation = clampUnit(saturation);
  const clampedLightness = clampUnit(lightness);
  const chroma = (1 - Math.abs(2 * clampedLightness - 1)) * clampedSaturation;
  const sector = (((hue % 360) + 360) % 360) / 60;
  const second = chroma * (1 - Math.abs((sector % 2) - 1));
  const [red, green, blue] = hueSectorChannels(sector, chroma, second);
  const lift = clampedLightness - chroma / 2;

  return {
    r: (red + lift) * 255,
    g: (green + lift) * 255,
    b: (blue + lift) * 255,
  };
}

function hwbToRgb(hue: number, whiteness: number, blackness: number): CrRgbColor {
  const white = clampUnit(whiteness);
  const black = clampUnit(blackness);
  if (white + black >= 1) {
    const gray = (white / (white + black)) * 255;

    return {r: gray, g: gray, b: gray};
  }

  const {r, g, b} = hslToRgb(hue, 1, 0.5);
  const adjust = (pure: number): number => pure * (1 - white - black) + white * 255;

  return {r: adjust(r), g: adjust(g), b: adjust(b)};
}

const LCSS_COLOR_TYPES: ReadonlySet<string> = new Set<string>([
  "rgb",
  "hsl",
  "hwb",
  "currentcolor",
  "lab",
  "lch",
  "oklab",
  "oklch",
  "srgb",
  "srgb-linear",
  "display-p3",
  "a98-rgb",
  "prophoto-rgb",
  "rec2020",
  "xyz",
  "xyz-d50",
  "xyz-d65",
]);

export function isLcssColorValue(value: unknown): boolean {
  const node = asObject(value);

  return node != null && typeof node.type === "string" && LCSS_COLOR_TYPES.has(node.type);
}
