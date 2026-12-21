import {defineIntlTag, receiverSlots} from "../define.js";
import {NULL_TO_OBJECT, supportedLocales} from "../options.js";
import {partsToString} from "../parts.js";
import {dateFormatterFor} from "./format-options.js";
import {formatPlan, mergeLiterals} from "./format-parts.js";
import {formatRangeParts} from "./range.js";
import resolvedDateTimeOptions from "./resolved-options.js";
import type {CrDateDefaults, CrDateFormatter, CrDateRequired, CrDateTimeFormatOptions, CrResolvedDateTimeFormatOptions} from "./types.js";
import {instantOf, toTimeValue} from "./wall-clock.js";
import type {Part, RangePart} from "../types.js";

interface CrSlots extends CrDateFormatter {
  boundFormat?: (date?: unknown) => string;
}

const slots = new WeakMap<object, CrSlots>();

function slotsOf(receiver: unknown, method: string): CrSlots {
  return receiverSlots(slots, receiver, `Intl.DateTimeFormat.prototype.${method}`);
}

function formatToPartsWith(formatter: CrDateFormatter, date: unknown): Part[] {
  return formatPlan(formatter, formatter.plan, instantOf(formatter, toTimeValue(date)));
}

export function createDateTimeFormat(locales: unknown, options: unknown, required: CrDateRequired, defaults: CrDateDefaults): CrDateTimeFormat {
  const format = Object.create(CrDateTimeFormat.prototype) as CrDateTimeFormat;
  slots.set(format, dateFormatterFor(locales, options, required, defaults));

  return format;
}

export class CrDateTimeFormat {
  constructor(locales?: string | readonly string[], options?: CrDateTimeFormatOptions) {
    slots.set(this, dateFormatterFor(locales, options, "any", "date"));
  }

  get format(): (date?: unknown) => string {
    const formatter = slotsOf(this, "format");
    formatter.boundFormat ??= (date?: unknown) => partsToString(formatToPartsWith(formatter, date));

    return formatter.boundFormat;
  }

  formatToParts(date?: unknown): Part[] {
    return mergeLiterals(formatToPartsWith(slotsOf(this, "formatToParts"), date));
  }

  formatRange(startDate: unknown, endDate: unknown): string {
    return partsToString(formatRangeParts(slotsOf(this, "formatRange"), startDate, endDate));
  }

  formatRangeToParts(startDate: unknown, endDate: unknown): RangePart[] {
    return formatRangeParts(slotsOf(this, "formatRangeToParts"), startDate, endDate);
  }

  resolvedOptions(): CrResolvedDateTimeFormatOptions {
    return resolvedDateTimeOptions(slotsOf(this, "resolvedOptions"));
  }

  static supportedLocalesOf(locales: unknown, options: unknown = undefined): string[] {
    return supportedLocales(locales, options, NULL_TO_OBJECT);
  }
}

defineIntlTag(CrDateTimeFormat.prototype, "Intl.DateTimeFormat");
