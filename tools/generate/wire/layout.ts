import {STATIC_KEYWORD_VALUES} from "./static-keyword-values.js";
import {STATIC_PROP_KEYS} from "./static-prop-keys.js";
import {DYNAMIC_KEY_BASE, DYNAMIC_VALUE_BASE, MAX_DYNAMIC_KEYS, RING_HEADER_BYTES} from "./vocabulary.js";

const WIRE_KEY_ID_LIMIT = 1 << 16;

export function assertWireLayout(): void {
  if (RING_HEADER_BYTES % 8 !== 0) {
    throw new Error(`RING_HEADER_BYTES (${RING_HEADER_BYTES}) must keep f64 payloads 8-byte aligned`);
  }

  if (DYNAMIC_KEY_BASE + MAX_DYNAMIC_KEYS > WIRE_KEY_ID_LIMIT) {
    throw new Error("dynamic key ids must fit the u16 key field of a SET_PROPS entry");
  }

  if (STATIC_PROP_KEYS.length >= DYNAMIC_KEY_BASE) {
    throw new Error("static prop keys overlap the dynamic key range");
  }

  if (STATIC_KEYWORD_VALUES.length >= DYNAMIC_VALUE_BASE) {
    throw new Error("static keyword values overlap the dynamic value range");
  }
}
