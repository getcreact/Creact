import {isEventProp} from "./event-handlers.js";
import {canCollapseTextChildren} from "./host-props.js";

type CrProps = Readonly<Record<string, unknown>>;

export type CrPropsChange = "none" | "handlers" | "rendered";

const REACT_ATTACHED_PROP = "ref";

const NO_PROPS: CrProps = Object.freeze({});

function isStyleObject(value: unknown): boolean {
  return typeof value === "object" && value !== null && !Array.isArray(value);
}

function sameTextList(a: readonly unknown[], b: readonly unknown[]): boolean {
  if (a.length !== b.length) return false;

  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false;

  return true;
}

function sameText(a: unknown, b: unknown): boolean {
  return Array.isArray(a) && Array.isArray(b) ? sameTextList(a, b) : a === b;
}

function sameRenderedChildren(a: unknown, b: unknown): boolean {
  const aIsText = canCollapseTextChildren(a);
  if (aIsText !== canCollapseTextChildren(b)) return false;

  return !aIsText || sameText(a, b);
}

function sameKeysAndValues(a: CrProps, b: CrProps): boolean {
  let count = 0;
  for (const key in a) {
    if (!(key in b) || a[key] !== b[key]) return false;

    count++;
  }
  for (const _key in b) count--;

  return count === 0;
}

function sameStyle(a: unknown, b: unknown): boolean {
  return isStyleObject(a) && isStyleObject(b) && sameKeysAndValues(a as CrProps, b as CrProps);
}

function valueChange(key: string, a: unknown, b: unknown): CrPropsChange {
  if (key === REACT_ATTACHED_PROP) return "none";

  if (key === "children") return sameRenderedChildren(a, b) ? "none" : "rendered";

  if (key === "style") return sameStyle(a, b) ? "none" : "rendered";

  const replacedHandler = typeof a === "function" && typeof b === "function" && isEventProp(key);

  return replacedHandler ? "handlers" : "rendered";
}

function countKeys(props: CrProps): number {
  let count = 0;
  for (const _key in props) count++;

  return count;
}

function judgedByReact(key: string, before: CrProps, after: CrProps, reactBefore: CrProps, reactAfter: CrProps): boolean {
  return before[key] === reactBefore[key] && after[key] === reactAfter[key] && key in reactAfter;
}

export function propsChange(before: CrProps, after: CrProps, reactBefore: CrProps = NO_PROPS, reactAfter: CrProps = NO_PROPS): CrPropsChange {
  if (before === after) return "none";

  let change: CrPropsChange = "none";
  let count = 0;
  for (const key in before) {
    if (!(key in after)) return "rendered";

    count++;
    if (before[key] === after[key] || (reactAfter !== NO_PROPS && judgedByReact(key, before, after, reactBefore, reactAfter))) {
      continue;
    }

    const value = valueChange(key, before[key], after[key]);
    if (value === "rendered") return "rendered";

    if (value === "handlers") change = "handlers";
  }

  return count === countKeys(after) ? change : "rendered";
}
