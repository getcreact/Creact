import {TAG_NUM_ARR, TAG_STR_ARR, TAG_UTF8} from "../../../compiler/runtime-js/src/reconciler/wire/opcodes.js";

const LONG_FORM_TAGS = [TAG_UTF8, TAG_STR_ARR, TAG_NUM_ARR];

const LENGTH_PREFIX_BYTES = 4;

export function lengthPrefixedFrames(frames: readonly Uint8Array[]): Uint8Array {
  const total = frames.reduce((sum, frame) => sum + LENGTH_PREFIX_BYTES + frame.byteLength, 0);
  const blob = new Uint8Array(total);
  const view = new DataView(blob.buffer);
  let offset = 0;
  for (const frame of frames) {
    view.setUint32(offset, frame.byteLength, true);
    blob.set(frame, offset + LENGTH_PREFIX_BYTES);
    offset += LENGTH_PREFIX_BYTES + frame.byteLength;
  }

  return blob;
}

function entryTagsWithLongForm(frames: readonly Uint8Array[]): Set<number> {
  const tags = new Set<number>();
  for (const frame of frames) {
    const words = new Uint32Array(frame.buffer, frame.byteOffset, frame.byteLength >> 2);
    for (const word of words) {
      const tag = (word >>> 16) & 0xff;
      const immediate = word >>> 24;
      if (immediate === 0 && LONG_FORM_TAGS.includes(tag)) tags.add(tag);
    }
  }

  return tags;
}

export function assertLongFormsEncoded(frames: readonly Uint8Array[]): void {
  const tags = entryTagsWithLongForm(frames);
  for (const tag of LONG_FORM_TAGS) {
    if (!tags.has(tag)) throw new Error(`ring-fixtures: no long-form entry with tag ${tag}`);
  }
}
