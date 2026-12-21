export type Options = Record<string, unknown>;

export interface Part {
  type: string;
  value: string;
}

export type RangeSource = "startRange" | "endRange" | "shared";

export interface RangePart extends Part {
  source: RangeSource;
}
