import {defineMethod} from "../define.js";
import {cachedFormatter} from "../formatter-cache.js";
import {defaultLocale} from "../locale/host-default.js";
import {localTimeZone} from "../time-zone/local-zone.js";
import {createDateTimeFormat} from "./date-time-format.js";
import type {CrDateDefaults, CrDateRequired} from "./types.js";

function install(name: string, required: CrDateRequired, defaults: CrDateDefaults): void {
  const formatterFor = cachedFormatter(
    64,
    (locales, options) => createDateTimeFormat(locales, options, required, defaults),
    () => `${defaultLocale()}|${localTimeZone()}`,
  );
  defineMethod(Date.prototype, name, function (this: Date, ...args: unknown[]): string {
    const time = Date.prototype.getTime.call(this);

    return Number.isNaN(time) ? "Invalid Date" : formatterFor(args[0], args[1]).format(time);
  });
}

export function patchDateLocaleMethods(): void {
  install("toLocaleString", "any", "all");
  install("toLocaleDateString", "date", "date");
  install("toLocaleTimeString", "time", "time");
}
