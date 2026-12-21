export const WIRE_VERSION = 2;

export const VOCAB_VERSION = 4;

export const RING_MAGIC = 0x52435243;
export const RING_HEADER_BYTES = 16;
export const RING_DEFAULT_CAPACITY = 1 << 20;

export const DYNAMIC_KEY_BASE = 16384;
export const DYNAMIC_VALUE_BASE = 16384;
export const MAX_DYNAMIC_KEYS = 16384;
export const MAX_DYNAMIC_VALUES = 16384;

export const MAX_SHADOWS = 8;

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

export const OPS: readonly string[] = [
  "OP_NOP",
  "OP_CREATE",
  "OP_DESTROY",
  "OP_APPEND_CHILD",
  "OP_REMOVE_CHILD",
  "OP_INSERT_BEFORE",
  "OP_SET_ROOT",
  "OP_DEFINE_KEY",
  "OP_SET_PROPS",
  "OP_RESET_TABLES",
];

export const TAGS: readonly string[] = ["TAG_NULL", "TAG_BOOL", "TAG_I32", "TAG_F32", "TAG_F64", "TAG_STR_ID", "TAG_UTF8", "TAG_STR_ARR", "TAG_NUM_ARR"];

export const DEFINE_KINDS: readonly string[] = ["DEFINE_PROP_KEY", "DEFINE_VALUE"];

interface Primitive {
  readonly name: string;
  readonly cpp: string;
}

export const PRIMITIVES: readonly Primitive[] = [
  {name: "box", cpp: "Box"},
  {name: "text", cpp: "Text"},
  {name: "image", cpp: "Image"},
  {name: "nineslice", cpp: "NineSlice"},
  {name: "sprite", cpp: "Sprite"},
  {name: "textinput", cpp: "TextInput"},
  {name: "svg", cpp: "Svg"},
];
