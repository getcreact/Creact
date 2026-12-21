import {sortKey} from "./sort-key.js";
import type {KeyOptions, SortKey} from "./types.js";

const KEY_CACHE_LIMIT = 4000;
const CACHED_LENGTH_LIMIT = 64;

export default function cachedSortKey(cache: Map<string, SortKey>, text: string, options: KeyOptions): SortKey {
  if (text.length > CACHED_LENGTH_LIMIT) return sortKey(text, options);

  let key = cache.get(text);
  if (!key) {
    key = sortKey(text, options);
    if (cache.size >= KEY_CACHE_LIMIT) cache.clear();
    cache.set(text, key);
  }

  return key;
}
