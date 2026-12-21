import {asArray, asObject} from "./lcss.js";

function isPerspectiveNone(token: unknown): boolean {
  const node = asObject(token);
  const call = node?.type === "function" ? asObject(node.value) : null;
  const args = asArray(call?.arguments) ?? [];
  const words = args.map((arg) => asObject(asObject(arg)?.value)).filter((word) => word?.type !== "white-space");

  return call?.name === "perspective" && words.length === 1 && words[0]?.value === "none";
}

export function hasPerspectiveNone(tokens: readonly unknown[]): boolean {
  return tokens.some(isPerspectiveNone);
}

export function withoutPerspectiveNone(tokens: readonly unknown[]): unknown[] {
  return tokens.filter((token) => !isPerspectiveNone(token));
}
