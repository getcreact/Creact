import fail from "./fail.ts";

export function numberFormat(locale: string, options?: Intl.NumberFormatOptions): Intl.NumberFormat {
  return new Intl.NumberFormat(locale, options);
}

export function partValue(parts: readonly Intl.NumberFormatPart[], type: string): string | undefined {
  return parts.find((part) => part.type === type)?.value;
}

export function requiredPart(parts: readonly Intl.NumberFormatPart[], type: string, where: string): string {
  return partValue(parts, type) ?? fail(`no ${type} part (${where})`);
}

export function hasPart(parts: readonly Intl.NumberFormatPart[], type: string): boolean {
  return parts.some((part) => part.type === type);
}

export function lastPart(parts: readonly Intl.NumberFormatPart[], where: string): Intl.NumberFormatPart {
  return parts.at(-1) ?? fail(`no parts (${where})`);
}
