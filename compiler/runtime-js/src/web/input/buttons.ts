export const PRIMARY_BUTTON = 0;

export const SECONDARY_BUTTON = 2;

export const DOUBLE_CLICK_DETAIL = 2;

const BUTTON_BITS: readonly number[] = [1, 4, 2, 8, 16];

export function buttonBit(button: number): number {
  return BUTTON_BITS[button] ?? 0;
}

export function clickType(button: number): "click" | "auxClick" {
  return button === PRIMARY_BUTTON ? "click" : "auxClick";
}
