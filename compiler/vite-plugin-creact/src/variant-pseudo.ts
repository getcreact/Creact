import type {CrVariantPseudo} from "./types.js";

export const VARIANT_PSEUDOS: readonly CrVariantPseudo[] = ["hover", "active", "focus"];

export function isVariantPseudo(name: string): name is CrVariantPseudo {
  return (VARIANT_PSEUDOS as readonly string[]).includes(name);
}
