export type GroupedEntry = readonly [key: string, value: string];

function groupBy(entries: readonly GroupedEntry[]): Record<string, string[]> {
  const groups = new Map<string, string[]>();
  for (const [key, value] of entries) groups.set(key, [...(groups.get(key) ?? []), value]);

  return Object.fromEntries([...groups].sort(([a], [b]) => a.localeCompare(b)));
}

export function joinedGroups(entries: readonly GroupedEntry[]): Record<string, string> {
  return Object.fromEntries(Object.entries(groupBy(entries)).map(([key, list]) => [key, list.join(" ")]));
}
