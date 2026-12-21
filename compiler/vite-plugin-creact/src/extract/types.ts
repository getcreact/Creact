export type CrFontFaceSource = {url: string} | {local: string};

export interface CrFontFace {
  family: string;
  weight: [number, number];
  style: "normal" | "italic" | "oblique";
  src: CrFontFaceSource[];
  unicodeRange?: [number, number][];
}

export interface CrFontManifest {
  faces: CrFontFace[];
}
