import {STATIC_KEYWORD_VALUES} from "./static-keyword-values.js";
import {STATIC_PROP_KEYS} from "./static-prop-keys.js";

export const VOCAB_VERSION = 4;
export const DYNAMIC_KEY_BASE = 16384;
export const DYNAMIC_VALUE_BASE = 16384;
export const MAX_DYNAMIC_KEYS = 16384;
export const MAX_DYNAMIC_VALUES = 16384;

export const STATIC_KEY_IDS: ReadonlyMap<string, number> = new Map(
  STATIC_PROP_KEYS.map((k, i) => [k, i + 1] as const),
);

export const STATIC_VALUE_IDS: ReadonlyMap<string, number> = new Map(
  STATIC_KEYWORD_VALUES.map((k, i) => [k, i + 1] as const),
);
