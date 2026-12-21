import {createHash} from "node:crypto";

import {MATRIX_PRELUDE, MATRIX_PROPS, MATRIX_VALUES} from "../fixtures/property-matrix-corpus";
import {createAccumulator} from "./extract";

export function matrixCss(property: string, value: string): string {
  const declaration = `${property}:${value}`;

  return `${MATRIX_PRELUDE}.t{${declaration}}@media (min-width:5px){.t{${declaration}}}@keyframes kf{from{${declaration}}to{${declaration}}}`;
}

export function matrixBundle(property: string, value: string): string {
  const acc = createAccumulator();
  acc.ingest(matrixCss(property, value), "matrix.css");

  return JSON.stringify({
    styles: acc.snapshot(),
    mq: acc.snapshotMq(),
    keyframes: acc.snapshotKeyframes(),
    summary: acc.flushSummary(),
  });
}

function propertyDigest(property: string): string {
  const hash = createHash("sha256");
  for (const value of MATRIX_VALUES) {
    hash.update(value);
    hash.update("\0");
    hash.update(matrixBundle(property, value));
    hash.update("\0");
  }

  return hash.digest("hex").slice(0, 16);
}

export function propertyMatrixDigests(): Record<string, string> {
  const digests: Record<string, string> = {};
  for (const property of MATRIX_PROPS) digests[property] = propertyDigest(property);

  return digests;
}
