export const RE_PICT = /\p{Extended_Pictographic}/u;
export const RE_FORMAT = /\p{Cf}/u;
export const RE_ALPHABETIC = /\p{Alphabetic}/u;
export const RE_NUMERIC = /\p{Nd}/u;

const BMP_SIZE = 0x10000;

export function cachedLookup(classify: (codePoint: number) => number): (codePoint: number) => number {
  let basicPlane: Uint8Array | null = null;
  const astral = new Map<number, number>();

  return (codePoint: number): number => {
    if (codePoint < BMP_SIZE) {
      basicPlane ??= new Uint8Array(BMP_SIZE);
      let stored = basicPlane[codePoint];
      if (stored === 0) {
        stored = classify(codePoint) + 1;
        basicPlane[codePoint] = stored;
      }

      return stored - 1;
    }

    let value = astral.get(codePoint);
    if (value === undefined) {
      value = classify(codePoint);
      astral.set(codePoint, value);
    }

    return value;
  };
}

export function utf16Length(codePoint: number): number {
  return codePoint >= BMP_SIZE ? 2 : 1;
}

export function isRegionalIndicator(codePoint: number): boolean {
  return codePoint >= 0x1f1e6 && codePoint <= 0x1f1ff;
}
