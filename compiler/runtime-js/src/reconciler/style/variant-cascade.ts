import type {CrVariantFlags, CrVariantState} from "./types.js";

export const VARIANT_CASCADE: readonly CrVariantState[] = ["focus", "hover", "active"];

function isVariantOn(state: CrVariantState | CrVariantFlags, variant: CrVariantState): boolean {
  return typeof state === "string" ? state === variant : Boolean(state[variant]);
}

export function variantBits(state?: CrVariantState | CrVariantFlags): number {
  if (!state) return 0;

  let bits = 0;
  for (let i = 0; i < VARIANT_CASCADE.length; i++) {
    if (isVariantOn(state, VARIANT_CASCADE[i])) bits |= 1 << i;
  }

  return bits;
}

export function variantsInBits(bits: number): CrVariantState[] {
  return VARIANT_CASCADE.filter((_, i) => (bits & (1 << i)) !== 0);
}
