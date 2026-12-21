import type {TokenOrValue} from "lightningcss";

import {asObject} from "../values/lcss.js";

function token(type: string, value: unknown): TokenOrValue {
  return {type: "token", value: {type, value}} as TokenOrValue;
}

function lengthPercentageTokens(value: unknown): TokenOrValue[] | null {
  const node = asObject(value);
  if (node?.type === "percentage") return [token("percentage", node.value)];

  if (node?.type === "dimension") return [{type: "length", value: node.value} as TokenOrValue];

  return null;
}

export function propertyInitialTokens(initialValue: unknown): TokenOrValue[] | null {
  const node = asObject(initialValue);
  if (node == null) return null;

  switch (node.type) {
    case "token-list":
      return Array.isArray(node.value) ? (node.value as TokenOrValue[]) : null;
    case "length":
      return [{type: "length", value: asObject(node.value)?.value} as TokenOrValue];
    case "length-percentage":
      return lengthPercentageTokens(node.value);
    case "number":
    case "integer":
      return [token("number", node.value)];
    case "percentage":
      return [token("percentage", node.value)];
    case "custom-ident":
      return [token("ident", node.value)];
    case "color":
    case "angle":
    case "time":
      return [{type: node.type, value: node.value} as TokenOrValue];
    default:
      return null;
  }
}
