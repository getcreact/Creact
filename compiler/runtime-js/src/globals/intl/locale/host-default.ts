import {platformLocale} from "../../platform-shim.js";
import {canonicalizeParts, formatLocale} from "./canonical.js";
import {FALLBACK_LOCALE, partsOfDataKey} from "./data-locales.js";
import {parseLocale} from "./parse.js";
import type {CrLocaleParts} from "./types.js";

interface HostDefault {
  readonly host: string | undefined;
  readonly locale: string;
  readonly parts: CrLocaleParts;
}

let cachedHostDefault: HostDefault | null = null;

function hostLocaleParts(host: string | undefined): CrLocaleParts {
  const parts = host ? parseLocale(host.replace(/_/g, "-")) : null;

  return parts ? canonicalizeParts(parts) : partsOfDataKey(FALLBACK_LOCALE);
}

function hostDefault(): HostDefault {
  const host = platformLocale().locale;
  if (cachedHostDefault === null || cachedHostDefault.host !== host) {
    const parts = hostLocaleParts(host);
    cachedHostDefault = {host, locale: formatLocale(parts), parts};
  }

  return cachedHostDefault;
}

export function defaultLocale(): string {
  return hostDefault().locale;
}

export function defaultLocaleParts(): CrLocaleParts {
  return hostDefault().parts;
}
