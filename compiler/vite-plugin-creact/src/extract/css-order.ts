import {isCSSRequest, type Rollup} from "vite";

import {cleanModuleId} from "../module-id.js";

const NON_GLOBAL_CSS_QUERY = /[?&](?:raw|url|inline|worker|sharedworker|transform-only)\b/;

export function isGlobalCssRequest(id: string): boolean {
  return isCSSRequest(id) && !NON_GLOBAL_CSS_QUERY.test(id);
}

interface CrModuleGraphView<T> {
  roots: readonly T[];

  imports(node: T): readonly T[];

  cssId(node: T): string | null;
}

export function cssImportOrder<T>(graph: CrModuleGraphView<T>): string[] {
  const order: string[] = [];
  const listed = new Set<string>();
  const visited = new Set<T>();
  const stack: {node: T; next: number; children: readonly T[]}[] = [];
  const enter = (node: T): void => {
    visited.add(node);
    const children = graph.cssId(node) === null ? graph.imports(node) : [];
    stack.push({node, next: 0, children});
  };

  for (const root of graph.roots) {
    if (visited.has(root)) continue;

    enter(root);
    for (let frame = stack.at(-1); frame !== undefined; frame = stack.at(-1)) {
      const child = frame.children[frame.next++];
      if (child !== undefined) {
        if (!visited.has(child)) enter(child);

        continue;
      }

      stack.pop();
      const css = graph.cssId(frame.node);
      if (css !== null && !listed.has(css)) {
        listed.add(css);
        order.push(css);
      }
    }
  }

  return order;
}

export function buildCssImportOrder(context: Rollup.PluginContext): string[] {
  const ids = [...context.getModuleIds()];

  return cssImportOrder<string>({
    roots: ids.filter((id) => context.getModuleInfo(id)?.isEntry),
    imports: (id) => {
      const info = context.getModuleInfo(id);

      return info ? [...info.importedIds, ...info.dynamicallyImportedIds] : [];
    },
    cssId: (id) => (isGlobalCssRequest(id) ? cleanModuleId(id) : null),
  });
}
