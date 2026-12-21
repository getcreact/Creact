export function dateParts(locale: string, options: Intl.DateTimeFormatOptions, time: number): Intl.DateTimeFormatPart[] {
  return new Intl.DateTimeFormat(locale, {timeZone: "UTC", ...options}).formatToParts(time);
}

export function normalizeSpaces(text: string): string {
  return text.replace(/ /g, " ");
}

export function quoteLiteral(text: string): string {
  const escaped = normalizeSpaces(text).replace(/'/g, "''");

  return escaped.replace(/[A-Za-z]+/g, (letters) => `'${letters}'`).replace(/''''/g, "''");
}

export function partValue(parts: readonly Intl.DateTimeFormatPart[], type: string): string {
  const part = parts.find((candidate) => candidate.type === type);
  if (!part) throw new Error(`no ${type} in ${JSON.stringify(parts)}`);

  return normalizeSpaces(part.value);
}
