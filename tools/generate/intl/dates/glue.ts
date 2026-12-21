import {HOUR_CYCLES, STYLES} from "./constants.ts";
import {template} from "./template.ts";
import type {Names, StyleData} from "./types.ts";

const GLUE_DATES: readonly Intl.DateTimeFormatOptions[] = [
  {month: "numeric", day: "numeric", year: "numeric"},
  {month: "short", day: "numeric", year: "numeric"},
  {month: "long", day: "numeric", year: "numeric"},
  {weekday: "long", month: "long", day: "numeric", year: "numeric"},
];

function dateFirstGlue(full: string, date: string, time: string): string | null {
  const dateAt = full.indexOf(date);
  const timeAt = full.indexOf(time, dateAt < 0 ? 0 : dateAt + date.length);
  if (dateAt < 0 || timeAt < 0) return null;

  return `${full.slice(0, dateAt)}{1}${full.slice(dateAt + date.length, timeAt)}{0}${full.slice(timeAt + time.length)}`;
}

function timeFirstGlue(full: string, date: string, time: string): string | null {
  const timeAt = full.indexOf(time);
  const dateAt = full.indexOf(date, timeAt + time.length);
  if (timeAt < 0 || dateAt < 0) return null;

  return `${full.slice(0, timeAt)}{0}${full.slice(timeAt + time.length, dateAt)}{1}${full.slice(dateAt + date.length)}`;
}

function glueOf(full: string, date: string, time: string): string | null {
  return dateFirstGlue(full, date, time) ?? timeFirstGlue(full, date, time);
}

export function applyGlue(glue: string, date: string, time: string): string {
  return glue.replace("{1}", date).replace("{0}", time);
}

export function glueIndex(options: Intl.DateTimeFormatOptions): number {
  if (options.month === "long" && options.weekday) return 3;
  if (options.month === "long") return 2;
  if (options.month === "short") return 1;

  return 0;
}

export function dateTimeGlue(locale: string, names: Names): string[] {
  const time = template(locale, {hour: "numeric", minute: "numeric"}, names, {});

  return GLUE_DATES.map((options) => {
    const prefer = {month: options.month, weekday: options.weekday};
    const date = template(locale, options, names, prefer);
    const full = template(locale, {...options, hour: "numeric", minute: "numeric"}, names, prefer);
    const glue = glueOf(full, date, time);
    if (!glue) throw new Error(`glue ${locale}: ${full} / ${date} / ${time}`);

    return glue;
  });
}

function hourCycleOf(locale: string, options: Intl.DateTimeFormatOptions): string {
  const hourCycle = new Intl.DateTimeFormat(locale, options).resolvedOptions().hourCycle;
  if (hourCycle === undefined) throw new Error(`no hour cycle for ${locale} ${JSON.stringify(options)}`);

  return hourCycle;
}

function verifyStyleCombos(locale: string, names: Names, styleGlue: readonly string[], dateStyles: readonly string[], timeStyles: readonly string[]): void {
  for (const [dateIndex, dateStyle] of STYLES.entries())
    for (const [timeIndex, timeStyle] of STYLES.entries()) {
      const full = template(locale, {dateStyle, timeStyle}, names, {});
      const glued = applyGlue(styleGlue[dateIndex] ?? "", dateStyles[dateIndex] ?? "", timeStyles[timeIndex] ?? "");
      if (full !== glued) throw new Error(`style combo ${locale} ${dateStyle}/${timeStyle}: ${full} vs ${glued}`);
    }
}

export function styleData(locale: string, names: Names): StyleData {
  const dateStyles = STYLES.map((style) => template(locale, {dateStyle: style}, names, {}));
  const timeStyles = HOUR_CYCLES.flatMap((hourCycle) => STYLES.map((style) => template(locale, {timeStyle: style, hourCycle}, names, {})));
  const hc = hourCycleOf(locale, {hour: "numeric"});
  const hc12 = hourCycleOf(locale, {hour: "numeric", hour12: true});
  const defaultTimeStyles = timeStyles.slice(hc === "h12" || hc === "h11" ? 0 : 4);
  const styleGlue = STYLES.map((style, i) => {
    const full = template(locale, {dateStyle: style, timeStyle: "short"}, names, {});
    const glue = glueOf(full, dateStyles[i] ?? "", defaultTimeStyles[3] ?? "");
    if (!glue) throw new Error(`style glue ${locale} ${style}: ${full}`);

    return glue;
  });
  verifyStyleCombos(locale, names, styleGlue, dateStyles, defaultTimeStyles);

  return {dateStyles, timeStyles, styleGlue, hc, hc12};
}
