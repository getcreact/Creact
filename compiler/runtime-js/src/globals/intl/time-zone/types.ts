export interface CrZoneTransition {
  readonly month: number;
  readonly weekday: number;
  readonly day: number;
  readonly time: number;
}

export interface CrZoneRule {
  readonly toDst: CrZoneTransition;
  readonly toStd: CrZoneTransition;
  readonly delta: number;
}

export interface CrExplicitOffsets {
  readonly first: number;
  readonly instants: readonly number[];
  readonly offsets: readonly number[];
}

export interface CrZoneInfo {
  readonly name: string;
  readonly index: number;
  readonly standardOffset: number;
  readonly rule: CrZoneRule | null;
  readonly explicit: CrExplicitOffsets | null;
  readonly metazone: string;
}

export type CrZoneSpec = Omit<CrZoneInfo, "name" | "index">;

export interface CrZoneEra {
  readonly from: number;
  readonly offset: number;
  readonly rule: CrZoneRule | null;
  readonly daylight: boolean;
}

export type CrZoneEraLookup = (zone: number, utcMs: number) => CrZoneEra | null;

export interface CrZoneTable {
  readonly zones: readonly CrZoneInfo[];
  readonly byName: ReadonlyMap<string, CrZoneInfo>;
  readonly utcAliases: ReadonlySet<string>;
}

export interface CrYearTransitions {
  readonly standardOffset: number;
  readonly rule: CrZoneRule;
  readonly yearStart: number;
  readonly yearEnd: number;
  readonly toDst: number;
  readonly toStd: number;
}

export type CrSeasonPair = readonly [number, number];
