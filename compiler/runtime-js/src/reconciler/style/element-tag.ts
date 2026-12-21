import type {CrMatchNode, CrProps} from "./types.js";

export const TAG_PROP = "__crTag";

export function tagOfProps(props: CrProps): string | undefined {
  const tag = props[TAG_PROP];

  return typeof tag === "string" ? tag : undefined;
}

export function tagOf(n: CrMatchNode): string | undefined {
  return n.rawProps === undefined ? undefined : tagOfProps(n.rawProps);
}
