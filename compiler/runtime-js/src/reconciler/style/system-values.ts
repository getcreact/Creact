import {type CrSafeArea, type CrSystemColors, platformValues} from "./platform-values.js";
import {setSystemVars} from "./vars.js";

const DEFAULT_ACCENT = {light: "#0078d4", dark: "#4cc2ff"} as const;

const DARK_TEXT_ABOVE = 0.4;

type CrDefaultedSystemColor = Exclude<keyof CrSystemColors, "highlight" | "highlightText">;

const DEFAULT_SYSTEM_COLORS: Readonly<Record<"light" | "dark", Readonly<Record<CrDefaultedSystemColor, string>>>> = {
  light: {canvas: "#ffffff", canvasText: "#000000", linkText: "#0000ee", grayText: "#808080", buttonFace: "#efefef", buttonText: "#000000"},
  dark: {canvas: "#121212", canvasText: "#ffffff", linkText: "#9e9eff", grayText: "#808080", buttonFace: "#6b6b6b", buttonText: "#ffffff"},
};

const HEX_COLOR = /^#([0-9a-f]{6})([0-9a-f]{2})?$/i;

function channelAt(rgb: string, at: number): number {
  return Number.parseInt(rgb.slice(at, at + 2), 16) / 255;
}

function linear(c: number): number {
  return c <= 0.03928 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4;
}

function luminance(color: string): number | null {
  const rgb = HEX_COLOR.exec(color)?.[1];
  if (rgb === undefined) return null;

  return 0.2126 * linear(channelAt(rgb, 0)) + 0.7152 * linear(channelAt(rgb, 2)) + 0.0722 * linear(channelAt(rgb, 4));
}

function accent(): string {
  const values = platformValues();

  return values.accent ?? DEFAULT_ACCENT[values.colorScheme];
}

function accentText(): string {
  const given = platformValues().accentText;
  if (given) return given;

  const lum = luminance(accent());

  return lum !== null && lum > DARK_TEXT_ABOVE ? "#000000" : "#ffffff";
}

function systemColor(name: CrDefaultedSystemColor): () => string {
  return () => {
    const values = platformValues();

    return values.systemColors[name] ?? DEFAULT_SYSTEM_COLORS[values.colorScheme][name];
  };
}

function highlight(): string {
  return platformValues().systemColors.highlight ?? accent();
}

function highlightText(): string {
  return platformValues().systemColors.highlightText ?? accentText();
}

function safeAreaInset(side: keyof CrSafeArea): () => string {
  return () => `${platformValues().safeArea[side]}px`;
}

function keyboardInsetTop(): string {
  const {height, softKeyboardInset} = platformValues();

  return `${softKeyboardInset > 0 ? height - softKeyboardInset : 0}px`;
}

function keyboardInsetWidth(): string {
  const {width, softKeyboardInset} = platformValues();

  return `${softKeyboardInset > 0 ? width : 0}px`;
}

function keyboardInsetHeight(): string {
  return `${platformValues().softKeyboardInset}px`;
}

const SYSTEM_VARS: ReadonlyMap<string, () => string> = new Map([
  ["creact-sys-accentcolor", accent],
  ["creact-sys-accentcolortext", accentText],
  ["creact-sys-canvas", systemColor("canvas")],
  ["creact-sys-canvastext", systemColor("canvasText")],
  ["creact-sys-highlight", highlight],
  ["creact-sys-highlighttext", highlightText],
  ["creact-sys-linktext", systemColor("linkText")],
  ["creact-sys-graytext", systemColor("grayText")],
  ["creact-sys-buttonface", systemColor("buttonFace")],
  ["creact-sys-buttontext", systemColor("buttonText")],
  ["creact-env-safe-area-inset-top", safeAreaInset("top")],
  ["creact-env-safe-area-inset-right", safeAreaInset("right")],
  ["creact-env-safe-area-inset-bottom", safeAreaInset("bottom")],
  ["creact-env-safe-area-inset-left", safeAreaInset("left")],
  ["creact-env-keyboard-inset-top", keyboardInsetTop],
  ["creact-env-keyboard-inset-left", () => "0px"],
  ["creact-env-keyboard-inset-width", keyboardInsetWidth],
  ["creact-env-keyboard-inset-height", keyboardInsetHeight],
]);

export function systemVarValue(name: string): string | undefined {
  return SYSTEM_VARS.get(name)?.();
}

export function installSystemValues(): void {
  setSystemVars(systemVarValue);
}
