import {CrCollator} from "./collator.js";
import {callableWithoutNew, defineIntlTag} from "./define.js";
import {CrDateTimeFormat} from "./date-time/date-time-format.js";
import {patchDateLocaleMethods} from "./date-time/date-patches.js";
import {CrListFormat} from "./list-format.js";
import {CrLocale} from "./locale/intl-locale.js";
import {crGetCanonicalLocales, crSupportedValuesOf} from "./locale/supported-values.js";
import {CrNumberFormat} from "./number/number-format.js";
import {patchNumberLocaleMethods} from "./number/number-patches.js";
import {CrPluralRules} from "./plural/plural-rules.js";
import {CrRelativeTimeFormat} from "./relative-time-format.js";
import {CrSegmenter} from "./segmenter.js";
import {patchStringLocaleMethods} from "./string-patches.js";

export const CrIntl = {
  Collator: CrCollator,
  DateTimeFormat: callableWithoutNew(CrDateTimeFormat),
  ListFormat: CrListFormat,
  Locale: CrLocale,
  NumberFormat: callableWithoutNew(CrNumberFormat),
  PluralRules: CrPluralRules,
  RelativeTimeFormat: CrRelativeTimeFormat,
  Segmenter: CrSegmenter,
  getCanonicalLocales: crGetCanonicalLocales,
  supportedValuesOf: crSupportedValuesOf,
};

defineIntlTag(CrIntl, "Intl");

export function installIntl(globals: Record<string, unknown>): void {
  if (typeof globals.Intl === "object" && globals.Intl !== null) return;

  Object.defineProperty(globals, "Intl", {
    value: CrIntl,
    writable: true,
    configurable: true,
    enumerable: false,
  });
  patchDateLocaleMethods();
  patchNumberLocaleMethods();
  patchStringLocaleMethods();
}
