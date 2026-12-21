import type {CrNativeShim} from "../types/shims.js";

export function native(): CrNativeShim | null {
  return globalThis.__cr_native ?? null;
}
