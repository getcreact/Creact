export type CodePointRange = readonly [first: number, last: number];

export interface ScriptLetters {
  readonly order: string;
  readonly notes: readonly string[];
}
