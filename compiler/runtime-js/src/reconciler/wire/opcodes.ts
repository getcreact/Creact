export const OP_NOP = 0;
export const OP_CREATE = 1;
export const OP_DESTROY = 2;
export const OP_APPEND_CHILD = 3;
export const OP_REMOVE_CHILD = 4;
export const OP_INSERT_BEFORE = 5;
export const OP_SET_ROOT = 6;
export const OP_DEFINE_KEY = 7;
export const OP_SET_PROPS = 8;
export const OP_RESET_TABLES = 9;

export const TAG_NULL = 0;
export const TAG_BOOL = 1;
export const TAG_I32 = 2;
export const TAG_F32 = 3;
export const TAG_F64 = 4;
export const TAG_STR_ID = 5;
export const TAG_UTF8 = 6;
export const TAG_STR_ARR = 7;
export const TAG_NUM_ARR = 8;

export const DEFINE_PROP_KEY = 0;
export const DEFINE_VALUE = 1;

export const WIRE_VERSION = 2;
export const RING_MAGIC = 0x52435243;
export const RING_HEADER_BYTES = 16;
export const RING_DEFAULT_CAPACITY = 1048576;

export const RING_ENGINE_SURFACE = {
  ring: "ring",
  dataBase: "ringDataBase",
  capacity: "ringCapacity",
  wireVersion: "ringWireVersion",
  vocabVersion: "ringVocabVersion",
  flush: "flush",
  putUtf8: "putUtf8",
  stats: "ringStats",
} as const;

export const PRIMITIVE_TYPE_NAMES = [
  "box",
  "text",
  "image",
  "nineslice",
  "sprite",
  "textinput",
  "svg",
] as const;

export type PrimitiveTypeName = (typeof PRIMITIVE_TYPE_NAMES)[number];

export const TYPE_IDS: Record<string, number> = {
  box: 0,
  text: 1,
  image: 2,
  nineslice: 3,
  sprite: 4,
  textinput: 5,
  svg: 6,
};
