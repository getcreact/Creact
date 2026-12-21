export type Entry<V> = [string, V];

export function* liveIterator<E, T>(list: readonly E[], pick: (item: E) => T): IterableIterator<T> {
  for (let index = 0; index < list.length; index++) yield pick(list[index]);
}

export function entryValues<V>(list: readonly Entry<V>[], key: string): V[] {
  return list.filter((entry) => entry[0] === key).map((entry) => entry[1]);
}

export function removeEntries<V>(list: Entry<V>[], key: string, after = -1): void {
  for (let index = list.length - 1; index > after; index--) if (list[index][0] === key) list.splice(index, 1);
}

export function setEntry<V>(list: Entry<V>[], entry: Entry<V>): void {
  const first = list.findIndex((existing) => existing[0] === entry[0]);
  if (first < 0) {
    list.push(entry);

    return;
  }

  list[first] = entry;
  removeEntries(list, entry[0], first);
}
