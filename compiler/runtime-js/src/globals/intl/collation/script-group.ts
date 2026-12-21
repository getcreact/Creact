import {CollationGroup} from "./types.js";

const SCRIPT_RANGES: readonly (readonly [from: number, to: number, group: CollationGroup])[] = [
  [0x0370, 0x03ff, CollationGroup.Greek],
  [0x0400, 0x052f, CollationGroup.Cyrillic],
  [0x0530, 0x058f, CollationGroup.Armenian],
  [0x0590, 0x05ff, CollationGroup.Hebrew],
  [0x0600, 0x06ff, CollationGroup.Arabic],
  [0x0700, 0x074f, CollationGroup.Syriac],
  [0x0750, 0x077f, CollationGroup.Arabic],
  [0x0780, 0x07bf, CollationGroup.Thaana],
  [0x07c0, 0x07ff, CollationGroup.Nko],
  [0x0870, 0x08ff, CollationGroup.Arabic],
  [0x0900, 0x0dff, CollationGroup.Indic],
  [0x0e00, 0x0e7f, CollationGroup.Thai],
  [0x0e80, 0x0eff, CollationGroup.Lao],
  [0x0f00, 0x0fff, CollationGroup.Tibetan],
  [0x1000, 0x109f, CollationGroup.Myanmar],
  [0x10a0, 0x10ff, CollationGroup.Georgian],
  [0x1100, 0x11ff, CollationGroup.Hangul],
  [0x1200, 0x139f, CollationGroup.Ethiopic],
  [0x13a0, 0x13ff, CollationGroup.Cherokee],
  [0x1780, 0x17ff, CollationGroup.Khmer],
  [0x1800, 0x18af, CollationGroup.Mongolian],
  [0x1c80, 0x1c8f, CollationGroup.Cyrillic],
  [0x1c90, 0x1cbf, CollationGroup.Georgian],
  [0x1f00, 0x1fff, CollationGroup.Greek],
  [0x2c00, 0x2c5f, CollationGroup.Glagolitic],
  [0x2c80, 0x2cff, CollationGroup.Coptic],
  [0x2d00, 0x2d2f, CollationGroup.Georgian],
  [0x2d80, 0x2ddf, CollationGroup.Ethiopic],
  [0x2de0, 0x2dff, CollationGroup.Cyrillic],
  [0x2e80, 0x2fdf, CollationGroup.Han],
  [0x3005, 0x3005, CollationGroup.Han],
  [0x3040, 0x30ff, CollationGroup.Kana],
  [0x3100, 0x312f, CollationGroup.Bopomofo],
  [0x3130, 0x318f, CollationGroup.Hangul],
  [0x31a0, 0x31bf, CollationGroup.Bopomofo],
  [0x31f0, 0x31ff, CollationGroup.Kana],
  [0x3400, 0x4dbf, CollationGroup.Han],
  [0x4e00, 0x9fff, CollationGroup.Han],
  [0xa640, 0xa69f, CollationGroup.Cyrillic],
  [0xa960, 0xa97f, CollationGroup.Hangul],
  [0xac00, 0xd7ff, CollationGroup.Hangul],
  [0xf900, 0xfaff, CollationGroup.Han],
  [0x20000, 0x3134f, CollationGroup.Han],
];

export default function scriptGroup(codePoint: number): CollationGroup {
  for (const [from, to, group] of SCRIPT_RANGES) {
    if (codePoint < from) break;
    if (codePoint <= to) return group;
  }

  return CollationGroup.Other;
}
