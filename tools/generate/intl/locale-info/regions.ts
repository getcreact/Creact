import {type GroupedEntry, joinedGroups} from "./groups.ts";

const DEFAULT_REGION_INFO = "h23 1 67";

function hourCycleOf(tag: string): string {
  return new Intl.Locale(tag).getHourCycles()[0] ?? "";
}

function mostCommon(values: readonly string[]): string {
  const counts = new Map<string, number>();
  for (const value of values) counts.set(value, (counts.get(value) ?? 0) + 1);
  const [winner] = [...counts].sort((a, b) => b[1] - a[1] || a[0].localeCompare(b[0]));

  return winner?.[0] ?? "";
}

export function regionHourCycles(languages: readonly string[], regions: readonly string[]): Map<string, string> {
  return new Map(regions.map((region) => [region, mostCommon(languages.map((language) => hourCycleOf(`${language}-${region}`)))]));
}

function weekInfoOf(region: string): string {
  const {firstDay, weekend} = new Intl.Locale(`und-${region}`).getWeekInfo();

  return `${firstDay} ${weekend.join("")}`;
}

export function regionInfos(regions: readonly string[], hourCycles: ReadonlyMap<string, string>): Record<string, string> {
  return joinedGroups(
    regions.flatMap((region): GroupedEntry[] => {
      const info = `${hourCycles.get(region)} ${weekInfoOf(region)}`;

      return info === DEFAULT_REGION_INFO ? [] : [[info, region]];
    }),
  );
}

export function hourCycleExceptions(languages: readonly string[], regions: readonly string[], hourCycles: ReadonlyMap<string, string>): string[] {
  return languages.flatMap((language) =>
    regions.flatMap((region) => {
      const cycle = hourCycleOf(`${language}-${region}`);

      return cycle === hourCycles.get(region) ? [] : [`${language}-${region}-${cycle}`];
    }),
  );
}
