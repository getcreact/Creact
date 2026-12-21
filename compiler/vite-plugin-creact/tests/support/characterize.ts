import {createAccumulator} from "./extract";

export interface CrCharacterization {
  readonly styles: unknown;
  readonly mq: unknown;
  readonly vars: unknown;
  readonly keyframes: unknown;
  readonly summary: string | null;
}

export function characterize(name: string, css: string): CrCharacterization {
  const acc = createAccumulator();
  acc.ingest(css, `${name}.css`);

  return {
    styles: acc.snapshot(),
    mq: acc.snapshotMq(),
    vars: acc.snapshotVars(),
    keyframes: acc.snapshotKeyframes(),
    summary: acc.flushSummary(),
  };
}
