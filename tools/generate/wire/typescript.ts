import {
  DEFINE_KINDS,
  DYNAMIC_KEY_BASE,
  DYNAMIC_VALUE_BASE,
  MAX_DYNAMIC_KEYS,
  MAX_DYNAMIC_VALUES,
  MAX_SHADOWS,
  OPS,
  PRIMITIVES,
  RING_DEFAULT_CAPACITY,
  RING_ENGINE_SURFACE,
  RING_HEADER_BYTES,
  RING_MAGIC,
  TAGS,
  VOCAB_VERSION,
  WIRE_VERSION,
} from "./vocabulary.js";
import {STATIC_KEYWORD_VALUES} from "./static-keyword-values.js";
import {STATIC_PROP_KEYS} from "./static-prop-keys.js";
import {hex, tsStringArray} from "../source-format.js";

export function staticPropKeysTs(): string {
  return `${tsStringArray("STATIC_PROP_KEYS", STATIC_PROP_KEYS, {exported: true})}
`;
}

export function staticKeywordValuesTs(): string {
  return `${tsStringArray("STATIC_KEYWORD_VALUES", STATIC_KEYWORD_VALUES, {exported: true})}
`;
}

export function internedTableTs(): string {
  return `import {STATIC_KEYWORD_VALUES} from "./static-keyword-values.js";
import {STATIC_PROP_KEYS} from "./static-prop-keys.js";

export const VOCAB_VERSION = ${VOCAB_VERSION};
export const DYNAMIC_KEY_BASE = ${DYNAMIC_KEY_BASE};
export const DYNAMIC_VALUE_BASE = ${DYNAMIC_VALUE_BASE};
export const MAX_DYNAMIC_KEYS = ${MAX_DYNAMIC_KEYS};
export const MAX_DYNAMIC_VALUES = ${MAX_DYNAMIC_VALUES};

export const STATIC_KEY_IDS: ReadonlyMap<string, number> = new Map(
  STATIC_PROP_KEYS.map((k, i) => [k, i + 1] as const),
);

export const STATIC_VALUE_IDS: ReadonlyMap<string, number> = new Map(
  STATIC_KEYWORD_VALUES.map((k, i) => [k, i + 1] as const),
);
`;
}

function tsConsts(names: readonly string[]): string {
  return names.map((name, index) => `export const ${name} = ${index};`).join("\n");
}

export function opcodesTs(): string {
  const oneLine = `export const PRIMITIVE_TYPE_NAMES = [${PRIMITIVES.map((primitive) => JSON.stringify(primitive.name)).join(", ")}] as const;`;
  const names = oneLine.length <= 100 ? oneLine : `export const PRIMITIVE_TYPE_NAMES = [\n${PRIMITIVES.map((primitive) => `  ${JSON.stringify(primitive.name)},`).join("\n")}\n] as const;`;
  const ids = PRIMITIVES.map((primitive, index) => `  ${primitive.name}: ${index},`).join("\n");

  return `${tsConsts(OPS)}

${tsConsts(TAGS)}

${tsConsts(DEFINE_KINDS)}

export const WIRE_VERSION = ${WIRE_VERSION};
export const RING_MAGIC = ${hex(RING_MAGIC)};
export const RING_HEADER_BYTES = ${RING_HEADER_BYTES};
export const RING_DEFAULT_CAPACITY = ${RING_DEFAULT_CAPACITY};

${ringSurfaceTs()}

${names}

export type PrimitiveTypeName = (typeof PRIMITIVE_TYPE_NAMES)[number];

export const TYPE_IDS: Record<string, number> = {
${ids}
};
`;
}

function ringSurfaceTs(): string {
  const body = Object.entries(RING_ENGINE_SURFACE)
    .map(([field, name]) => `  ${field}: ${JSON.stringify(name)},`)
    .join("\n");

  return `export const RING_ENGINE_SURFACE = {\n${body}\n} as const;`;
}

export function styleLimitsTs(): string {
  return `export const MAX_SHADOWS = ${MAX_SHADOWS};
`;
}
