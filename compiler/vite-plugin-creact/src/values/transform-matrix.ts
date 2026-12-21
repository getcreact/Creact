import {asArray, asObject} from "./lcss.js";
import {effectNum} from "./number-format.js";

const MATRIX_CELLS = ["a", "b", "c", "d", "e", "f"] as const;

const MATRIX3D_ZERO_CELLS = ["m13", "m14", "m23", "m24", "m31", "m32", "m34", "m43"] as const;

function isNumber(cell: unknown): cell is number {
  return typeof cell === "number";
}

function matrixText(cells: readonly unknown[]): string | null {
  if (cells.length !== MATRIX_CELLS.length || !cells.every(isNumber)) return null;

  return `matrix(${cells.map(effectNum).join(", ")})`;
}

export function matrixNodeText(value: unknown): string | null {
  const node = asObject(value);

  return matrixText(asArray(value) ?? MATRIX_CELLS.map((cell) => node?.[cell]));
}

export function matrix3dText(value: unknown): string | null {
  const matrix = asObject(value);
  if (matrix == null) return null;

  const flat = MATRIX3D_ZERO_CELLS.every((cell) => matrix[cell] === 0) && matrix.m33 === 1 && matrix.m44 === 1;

  return flat ? matrixText([matrix.m11, matrix.m12, matrix.m21, matrix.m22, matrix.m41, matrix.m42]) : null;
}
