import type {CrNode} from "./types.js";

export function asObject(value: unknown): CrNode | null {
  return typeof value === "object" && value !== null ? (value as CrNode) : null;
}

export function asArray(value: unknown): readonly unknown[] | null {
  return Array.isArray(value) ? (value as readonly unknown[]) : null;
}

export function asString(value: unknown): string | null {
  return typeof value === "string" ? value : null;
}

export function typeTag(value: unknown): string {
  const node = asObject(value);

  return typeof node?.type === "string" ? node.type : "";
}
