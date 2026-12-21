export interface Transition {
  readonly at: number;
  readonly before: number;
  readonly after: number;
}

export interface RuleTransition {
  readonly m: number;
  readonly wd: number;
  readonly day: number;
  readonly time: number;
}

export interface Rule {
  readonly std: number;
  readonly dst: number;
  readonly toDst: RuleTransition;
  readonly toStd: RuleTransition;
}

export interface RuleEra {
  readonly from: number;
  readonly offset: number;
  readonly rule: Rule;
}

export interface FixedEra {
  readonly from: number;
  readonly offset: number;
  readonly daylight: boolean;
}

export type Era = RuleEra | FixedEra;

export interface ZoneHistory {
  readonly rules: string[];
  readonly eras: string[];
  readonly index: number[];
}

export interface ZonesReport {
  fixedOffset: number;
  rule: number;
  readonly explicit: string[];
}

export interface ZonesData {
  readonly canonical: readonly string[];
  readonly zoneSpec: readonly number[];
  readonly specs: readonly string[];
  readonly rules: readonly string[];
  readonly explicit: readonly string[];
  readonly zoneAliases: readonly (readonly [string, string])[];
  readonly utcAliases: readonly string[];
  readonly history: ZoneHistory;
  readonly report: ZonesReport;
}
