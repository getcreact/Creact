import {contextMatches} from "../../src/reconciler/style/element-match.js";
import {TAG_PROP} from "../../src/reconciler/style/element-tag.js";
import type {CrCompoundTest, CrContextCondition, CrMatchNode, CrNthTest, CrPseudoTest} from "../../src/reconciler/style/types.js";

export type CrTestMatchNode = {-readonly [K in keyof CrMatchNode]: CrMatchNode[K]};

export function el(tag: string, props: Record<string, unknown> = {}, children: CrMatchNode[] = []): CrTestMatchNode {
  const node: CrTestMatchNode = {
    classKey: typeof props.className === "string" ? props.className : "",
    variantState: {},
    parent: null,
    rawProps: {[TAG_PROP]: tag, ...props},
    children,
    kind: "element",
  };
  for (const child of children) (child as CrTestMatchNode).parent = node;

  return node;
}

export function text(value: string): CrTestMatchNode {
  return {classKey: "", variantState: {}, parent: null, rawProps: {children: value}, kind: "text"};
}

export function listRows(count: number, props: (i: number) => Record<string, unknown> = () => ({})): CrTestMatchNode[] {
  const rows = Array.from({length: count}, (_, i) => el("li", props(i)));
  el("ul", {}, rows);

  return rows;
}

export function on(is: CrCompoundTest): CrContextCondition {
  return {is};
}

export function withClass(className: string): CrContextCondition {
  return {self: [className]};
}

export function pseudo(test: CrPseudoTest): CrContextCondition {
  return on({pseudo: [test]});
}

export function nth(kind: CrNthTest["nth"], a: number, b: number, of?: CrContextCondition[]): CrContextCondition {
  return pseudo({nth: kind, a, b, of});
}

export function state(name: string): CrContextCondition {
  return on({state: name});
}

export function attr(name: string, op?: "=" | "~=", value?: string): CrContextCondition {
  return on({attrs: [op === undefined ? [name] : [name, op, value]]});
}

export function matchingIndexes(nodes: readonly CrMatchNode[], condition: CrContextCondition): number[] {
  return nodes.flatMap((node, index) => (contextMatches(condition, node) ? [index] : []));
}
