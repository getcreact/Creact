import {defaultLocale} from "./locale/host-default.js";

function localesKey(value: unknown): string | null {
  if (value === undefined) return "";
  if (typeof value === "string") return JSON.stringify(value);
  if (Array.isArray(value) && value.every((item) => typeof item === "string")) {
    return JSON.stringify(value);
  }

  return null;
}

function isPlainObject(value: unknown): value is Record<string, unknown> {
  return typeof value === "object" && value !== null && Object.getPrototypeOf(value) === Object.prototype;
}

function isCacheableOption(value: unknown): boolean {
  return value === undefined || typeof value === "string" || typeof value === "number" || typeof value === "boolean";
}

function optionsKey(value: unknown): string | null {
  if (value === undefined) return "";
  if (!isPlainObject(value)) return null;

  let key = "";
  for (const name of Object.getOwnPropertyNames(value).sort()) {
    const descriptor = Object.getOwnPropertyDescriptor(value, name);
    if (!descriptor || !("value" in descriptor) || !isCacheableOption(descriptor.value)) return null;
    key += JSON.stringify([name, typeof descriptor.value, String(descriptor.value)]);
  }

  return key;
}

export function cachedFormatter<T>(limit: number, create: (locales: unknown, options: unknown) => T, context: () => string = defaultLocale): (locales: unknown, options: unknown) => T {
  const cache = new Map<string, T>();

  return (locales, options) => {
    const localesPart = localesKey(locales);
    const optionsPart = localesPart === null ? null : optionsKey(options);
    if (optionsPart === null) return create(locales, options);

    const key = `${localesPart}|${optionsPart}|${context()}`;
    let formatter = cache.get(key);
    if (formatter === undefined) {
      formatter = create(locales, options);
      if (cache.size >= limit) cache.clear();
      cache.set(key, formatter);
    }

    return formatter;
  };
}
