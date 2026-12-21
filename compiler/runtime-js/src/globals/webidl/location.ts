export function locationHref(): string | undefined {
  const href = (globalThis as {location?: {href?: unknown}}).location?.href;

  return typeof href === "string" ? href : undefined;
}

export function withoutFragment(href: string): string {
  const hash = href.indexOf("#");

  return hash < 0 ? href : href.slice(0, hash);
}
