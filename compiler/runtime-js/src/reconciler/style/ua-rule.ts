import type {CrCompoundTest, CrContextCondition, CrStyleObject} from "./types.js";

export type CrUaRule = readonly [selector: string, when: CrContextCondition, props: CrStyleObject];

export function onTag(tag: string, extra?: CrCompoundTest): CrContextCondition {
  return {is: {tag, ...extra}};
}

export function uaRule(tag: string, props: CrStyleObject, state?: string): CrUaRule {
  if (state === undefined) return [tag, onTag(tag), props];

  return [`${tag}:${state}`, onTag(tag, {state}), props];
}

export function attrRule(tag: string, attr: string, props: CrStyleObject, value?: string): CrUaRule {
  const test = value === undefined ? ([attr] as const) : ([attr, "=", value] as const);
  const selector = value === undefined ? `${tag}[${attr}]` : `${tag}[${attr}=${value}]`;

  return [selector, onTag(tag, {attrs: [test]}), props];
}
