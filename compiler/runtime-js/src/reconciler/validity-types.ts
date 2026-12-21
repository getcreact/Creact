import type {CrProps} from "./elements/types.js";
import type {CrInstance} from "./instance-types.js";

export type CrValidityFlag = "customError" | "valueMissing" | "typeMismatch" | "patternMismatch" | "tooLong" | "tooShort" | "rangeUnderflow" | "rangeOverflow" | "stepMismatch" | "badInput";

export type CrValidityState = Readonly<Record<CrValidityFlag | "valid", boolean>>;

export interface CrField {
  readonly node: CrInstance;
  readonly props: CrProps;
  readonly tag: string;
  readonly type: string;
  readonly value: string;
}
