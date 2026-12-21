import type {CrElementBehavior} from "./types.js";

const byTag = new Map<string, readonly CrElementBehavior[]>();

const everyElement: CrElementBehavior[] = [];

const resolved = new Map<string | undefined, readonly CrElementBehavior[]>();

export function registerElementBehavior(tag: string, behavior: CrElementBehavior): void {
  resolved.clear();
  if (tag === "*") everyElement.push(behavior);
  else byTag.set(tag, [...(byTag.get(tag) ?? []), behavior]);
}

export function behaviorsFor(tag: string | undefined): readonly CrElementBehavior[] {
  let list = resolved.get(tag);
  if (!list) {
    list = [...((tag !== undefined && byTag.get(tag)) || []), ...everyElement];
    resolved.set(tag, list);
  }

  return list;
}
