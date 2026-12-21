import type {CrElementState, CrProps} from "./types.js";

export function withDefaults(props: CrProps, defaults: CrProps): CrProps {
  let out: CrProps | null = null;
  for (const key in defaults) {
    if (props[key] !== undefined) continue;

    out ??= {...props};
    out[key] = defaults[key];
  }

  return out ?? props;
}

export function focusable(props: CrProps): CrProps {
  if (props.tabIndex !== undefined || props.disabled) return props;

  return {...props, tabIndex: 0};
}

export function numberOr(value: unknown, fallback: number): number {
  const parsed = typeof value === "number" ? value : Number.parseFloat(String(value ?? ""));

  return Number.isFinite(parsed) ? parsed : fallback;
}

export function percent(fraction: number): string {
  return `${(Math.min(1, Math.max(0, fraction)) * 100).toFixed(3)}%`;
}

export function initOpenState(props: CrProps, state: CrElementState): void {
  state.open = !!props.open;
}

export function withOpenState(props: CrProps, state: CrElementState): CrProps {
  const open = state.open === true;

  return !!props.open === open ? props : {...props, open};
}

export function decimalsOf(value: number): number {
  return (String(value).split(".")[1] ?? "").length;
}
