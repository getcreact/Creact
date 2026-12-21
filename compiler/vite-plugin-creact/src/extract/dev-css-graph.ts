import {existsSync} from "node:fs";
import path from "node:path";
import type {ModuleNode, ResolvedConfig, ViteDevServer} from "vite";

import {cleanModuleId} from "../module-id.js";
import {cssImportOrder, isGlobalCssRequest} from "./css-order.js";
import {htmlEntries} from "./html-entries.js";

const PREBUNDLED_DEP = /\/node_modules\/\.vite\//;

function rollupInputs(config: ResolvedConfig): string[] {
  const input = config.build.rollupOptions.input;
  if (typeof input === "string") return [input];

  if (Array.isArray(input)) return input;

  if (input && typeof input === "object") return Object.values(input);

  const html = path.join(config.root, "index.html");

  return existsSync(html) ? [html] : [];
}

function configuredInputs(config: ResolvedConfig): string[] {
  return rollupInputs(config).flatMap((entry) => (entry.endsWith(".html") ? htmlEntries(path.resolve(config.root, entry)) : [entry]));
}

function entryUrl(root: string, entry: string): string {
  const rootRelative = entry.startsWith("/") && existsSync(path.join(root, entry));
  const file = rootRelative ? path.join(root, entry) : path.resolve(root, entry);
  const relative = path.relative(root, file);
  if (relative.startsWith("..") || path.isAbsolute(relative)) {
    return `/@fs/${file.replaceAll("\\", "/")}`;
  }

  return `/${relative.replaceAll("\\", "/")}`;
}

function childUrls(node: ModuleNode | undefined): string[] {
  if (!node || isGlobalCssRequest(node.url)) return [];

  return [...node.importedModules].map((dep) => dep.url).filter((url) => !PREBUNDLED_DEP.test(url));
}

async function transformAll(server: ViteDevServer, urls: readonly string[]): Promise<string[]> {
  const next = await Promise.all(
    urls.map(async (url) => {
      try {
        await server.transformRequest(url);
      } catch {
        return [];
      }

      return childUrls(await server.moduleGraph.getModuleByUrl(url));
    }),
  );

  return next.flat();
}

async function crawl(server: ViteDevServer, roots: readonly string[]): Promise<void> {
  const seen = new Set<string>(roots);
  let frontier = [...roots];
  while (frontier.length > 0) {
    const discovered = await transformAll(server, frontier);
    frontier = [];
    for (const url of discovered) {
      if (seen.has(url)) continue;

      seen.add(url);
      frontier.push(url);
    }
  }
}

export async function devCssOrder(server: ViteDevServer): Promise<string[] | null> {
  const roots = configuredInputs(server.config).map((entry) => entryUrl(server.config.root, entry));
  if (roots.length === 0) return null;

  await crawl(server, roots);
  const rootNodes: ModuleNode[] = [];
  for (const url of roots) {
    const node = await server.moduleGraph.getModuleByUrl(url);
    if (node) rootNodes.push(node);
  }

  return cssImportOrder<ModuleNode>({
    roots: rootNodes,
    imports: (node) => [...node.importedModules],
    cssId: (node) => (node.id && isGlobalCssRequest(node.url) ? cleanModuleId(node.id) : null),
  });
}
