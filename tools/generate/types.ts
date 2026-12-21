export interface GeneratedFile {
  readonly path: string;
  readonly content: string | Uint8Array;
}

export interface GenerateTarget {
  readonly name: string;
  readonly source: string;
  readonly files: () => GeneratedFile[] | Promise<GeneratedFile[]>;
}
