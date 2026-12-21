export const MAX_IMMEDIATE = 255;

export function isEncodable(value: unknown): boolean {
  const type = typeof value;

  return value !== undefined && type !== "function" && type !== "symbol";
}

export function isNumberArray(values: unknown[]): values is number[] {
  if (values.length === 0) return false;

  for (const value of values) if (typeof value !== "number") return false;

  return true;
}

export function paddedTo4(bytes: number): number {
  return (bytes + 3) & ~3;
}

export function fitsImmediate(count: number): boolean {
  return count > 0 && count <= MAX_IMMEDIATE;
}
