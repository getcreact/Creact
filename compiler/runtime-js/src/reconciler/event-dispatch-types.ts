import type {CrEventSpec} from "./event-specs.js";
import type {CrSyntheticEvent} from "./synthetic-event.js";

export type CrLocalBoxes = ReadonlyMap<number, readonly number[]>;

export interface CrPhaseRun {
  readonly spec: CrEventSpec;
  readonly event: CrSyntheticEvent;
  readonly props: readonly string[];
  readonly boxes: CrLocalBoxes | null;
}
