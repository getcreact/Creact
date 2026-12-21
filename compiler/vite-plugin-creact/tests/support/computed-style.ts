import path from "node:path";

import {extractFiles} from "./extract";

type CrVariantFlags = Partial<Record<"hover" | "active" | "focus", boolean>>;

interface CrStyleNode {
  classKey: string;
  variantState: CrVariantFlags;
  parent: CrStyleNode | null;
}

interface CrRuntimeElementStyle {
  buildPropsForHost(props: Record<string, unknown>, state?: CrVariantFlags, node?: CrStyleNode | null): Record<string, unknown>;
}

interface CrRuntimeInstaller {
  default(): void;
}

interface CrRuntimeInvalidation {
  invalidateStyleCache(): void;

  invalidateVarCache(): void;
}

export interface CrAncestor {
  className: string;
  state?: CrVariantFlags;
  style?: Record<string, unknown>;
}

interface CrComputeOptions {
  state?: CrVariantFlags;
  style?: Record<string, unknown>;
  viewport?: {width: number; height: number};
}

const RUNTIME_STYLE_DIR = path.resolve(import.meta.dir, "../../../runtime-js/src/reconciler/style");

const {buildPropsForHost} = (await import(path.join(RUNTIME_STYLE_DIR, "element-style.ts"))) as CrRuntimeElementStyle;

const {invalidateStyleCache, invalidateVarCache} = (await import(path.join(RUNTIME_STYLE_DIR, "invalidation.ts"))) as CrRuntimeInvalidation;

const {default: installMediaQueries} = (await import(path.join(RUNTIME_STYLE_DIR, "install-media-queries.ts"))) as CrRuntimeInstaller;

const {default: installContextMatcher} = (await import(path.join(RUNTIME_STYLE_DIR, "install-context-matcher.ts"))) as CrRuntimeInstaller;

installMediaQueries();
installContextMatcher();

const hostGlobals = globalThis as unknown as Record<string, unknown>;

const DEFAULT_VIEWPORT = {width: 1280, height: 720};

const INSTALLED_GLOBALS = ["__cr_styles", "__cr_styles_mq", "__cr_vars", "__cr_viewport"];

export interface CrStyleTables {
  styles: unknown;
  mq: unknown;
  vars: unknown;
}

function withTables<T>(tables: CrStyleTables, viewport: unknown, run: () => T): T {
  const {styles, mq, vars} = tables;
  hostGlobals.__cr_styles = styles;
  hostGlobals.__cr_styles_mq = mq;
  hostGlobals.__cr_vars = vars;
  hostGlobals.__cr_viewport = viewport ?? DEFAULT_VIEWPORT;
  invalidateStyleCache();
  invalidateVarCache();
  try {
    return run();
  } finally {
    for (const name of INSTALLED_GLOBALS) delete hostGlobals[name];
    invalidateStyleCache();
    invalidateVarCache();
  }
}

function resolveChain(chain: readonly CrAncestor[]): Record<string, unknown> {
  let parent: CrStyleNode | null = null;
  let props: Record<string, unknown> = {};
  for (const element of chain) {
    const node: CrStyleNode = {
      classKey: element.className,
      variantState: element.state ?? {},
      parent,
    };
    props = buildPropsForHost({className: element.className, style: element.style}, node.variantState, node);
    parent = node;
  }

  return props;
}

export function computedStyleFiles(files: Record<string, string>, className: string, options: CrComputeOptions = {}): Record<string, unknown> {
  return computedStyleFromTables(extractFiles(files), className, options);
}

export function computedStyleFromTables(tables: CrStyleTables, className: string, options: CrComputeOptions = {}): Record<string, unknown> {
  return withTables(tables, options.viewport, () => buildPropsForHost({className, style: options.style}, options.state));
}

export function computedStyleIn(css: string, chain: readonly (CrAncestor | string)[], options: CrComputeOptions = {}): Record<string, unknown> {
  const elements = chain.map((e) => (typeof e === "string" ? {className: e} : e));

  return withTables(extractFiles({"test.css": css}), options.viewport, () => resolveChain(elements));
}

export function computedStyle(css: string, className: string, options: CrComputeOptions = {}): Record<string, unknown> {
  return computedStyleFiles({"test.css": css}, className, options);
}

export function paddingLeft(props: Record<string, unknown>): unknown {
  return props.paddingLeft ?? props.paddingX ?? props.padding;
}
