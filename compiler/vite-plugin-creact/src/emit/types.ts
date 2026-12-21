import type {CrEmitContext} from "../types.js";

export type CrPropertyEmitter = (context: CrEmitContext, property: string, value: unknown) => void;

export type CrPropertyEmitterTable = Record<string, CrPropertyEmitter>;

export type CrTokenEmitter = (context: CrEmitContext, property: string, tokens: readonly unknown[]) => void;

export type CrRectSide = "Top" | "Right" | "Bottom" | "Left";

export type CrFieldReader = (value: unknown) => string | null;

export interface CrTimingField {
  readonly initial: string;
  readonly read: CrFieldReader;
}

export interface CrTimingKind {
  readonly category: "transition" | "animation";
  readonly fields: Readonly<Record<string, CrTimingField>>;
}
