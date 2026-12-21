interface CrMapLike<K, V> {
  get(key: K): V | undefined;

  set(key: K, value: V): unknown;
}

export function getOrInsert<K, V>(map: CrMapLike<K, V>, key: K, create: () => V): V {
  const existing = map.get(key);
  if (existing !== undefined) return existing;

  const created = create();
  map.set(key, created);

  return created;
}

export function appendTo<K, V>(map: CrMapLike<K, V[]>, key: K, value: V): void {
  getOrInsert(map, key, () => []).push(value);
}

export function emptyRecord<T>(): Record<string, T> {
  return Object.create(null) as Record<string, T>;
}
