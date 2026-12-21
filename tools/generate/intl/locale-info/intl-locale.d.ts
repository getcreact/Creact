declare namespace Intl {
  interface LocaleWeekInfo {
    readonly firstDay: number;
    readonly weekend: readonly number[];
    readonly minimalDays: number;
  }

  interface LocaleTextInfo {
    readonly direction: "ltr" | "rtl";
  }

  interface Locale {
    getHourCycles(): string[];
    getWeekInfo(): LocaleWeekInfo;
    getTextInfo(): LocaleTextInfo;
  }
}
