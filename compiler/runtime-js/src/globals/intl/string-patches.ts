import {CrCollator} from "./collator.js";
import {defineMethod} from "./define.js";
import {cachedFormatter} from "./formatter-cache.js";
import {canonicalizeLocaleList} from "./locale/canonical.js";
import {defaultLocale} from "./locale/host-default.js";
import {parseLocale} from "./locale/parse.js";

function receiverString(self: unknown, method: string): string {
  if (self === null || self === undefined) {
    throw new TypeError(`String.prototype.${method} called on null or undefined`);
  }

  return `${self as string}`;
}

function caseLanguage(locales: unknown): string {
  const [requested = defaultLocale()] = canonicalizeLocaleList(locales);

  return parseLocale(requested)?.language ?? "en";
}

const MARK_ABOVE = "[\u0300-\u0314\u033d-\u0344\u0346\u034a-\u034c\u0350-\u0352\u0357\u035b\u0363-\u036f]";
const LT_MORE_ABOVE = new RegExp(`([IJĮ])(?=${MARK_ABOVE})`, "g");
const LT_SOFT_DOTTED_DOT = /([ijįɨіјḭị])\u0307/g;

export function localeUpperCase(text: string, language: string): string {
  if (language === "tr" || language === "az") return text.replace(/i/g, "İ").toUpperCase();
  if (language === "lt") return text.replace(LT_SOFT_DOTTED_DOT, "$1").toUpperCase();

  return text.toUpperCase();
}

function turkicLowerCase(text: string): string {
  return text
    .replace(/I\u0307/g, "i")
    .replace(/I/g, "ı")
    .replace(/İ/g, "i")
    .toLowerCase();
}

function lithuanianLowerCase(text: string): string {
  return text
    .replace(/Ì/g, "i\u0307\u0300")
    .replace(/Í/g, "i\u0307\u0301")
    .replace(/Ĩ/g, "i\u0307\u0303")
    .replace(LT_MORE_ABOVE, (letter) => `${letter.toLowerCase()}\u0307`)
    .toLowerCase();
}

export function localeLowerCase(text: string, language: string): string {
  if (language === "tr" || language === "az") return turkicLowerCase(text);
  if (language === "lt") return lithuanianLowerCase(text);

  return text.toLowerCase();
}

export function patchStringLocaleMethods(proto: object = String.prototype): void {
  const collatorFor = cachedFormatter(16, (locales, options) => new CrCollator(locales, options));

  defineMethod(proto, "localeCompare", function (this: unknown, that: unknown, ...rest: unknown[]) {
    const text = receiverString(this, "localeCompare");

    return collatorFor(rest[0], rest[1]).compare(text, `${that as string}`);
  });
  defineMethod(proto, "toLocaleUpperCase", function (this: unknown, ...rest: unknown[]) {
    return localeUpperCase(receiverString(this, "toLocaleUpperCase"), caseLanguage(rest[0]));
  });
  defineMethod(proto, "toLocaleLowerCase", function (this: unknown, ...rest: unknown[]) {
    return localeLowerCase(receiverString(this, "toLocaleLowerCase"), caseLanguage(rest[0]));
  });
}
