export enum ControlColor {
  Accent = "var(--creact-sys-accentcolor)",
  AccentText = "var(--creact-sys-accentcolortext)",
  UsedAccent = "-creact-accent-color",
  UsedAccentText = "-creact-accent-color-text",
  FieldBorder = "#767676",
  Track = "rgba(128, 128, 128, 0.3)",
}

export const FADED_CONTROL = {opacity: 0.5} as const;

export const SHOWN_PART = {display: "flex"} as const;

export const CONTROL_PART = {pointerEvents: "none", flexShrink: 0} as const;
