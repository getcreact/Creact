export const CR_HANDLE: unique symbol = Symbol.for("creact.handle");

export function handleOf(value: unknown): number {
  if (typeof value === "number") return value;

  if (value && typeof value === "object" && CR_HANDLE in value) {
    const handle = (value as {[CR_HANDLE]: unknown})[CR_HANDLE];

    return typeof handle === "number" ? handle : 0;
  }

  return 0;
}
