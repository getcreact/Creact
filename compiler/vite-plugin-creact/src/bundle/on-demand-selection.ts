import path from "node:path";

import {FEATURE_USES, isReactPackageSource, STYLE_FEATURES} from "./on-demand-features.js";
import {DEVELOPMENT_GLOBALS, isOnDemandGlobal, ON_DEMAND_GLOBALS, ON_DEMAND_USES, UNTRACEABLE_USE} from "./on-demand-globals.js";
import {collectScopedUses, isScopedGlobal} from "./on-demand-scope.js";
import type {CrFeaturesOptions, CrGlobalsOptions, CrOnDemandModules, CrOnDemandSelection} from "./types.js";

const GATE_RE = /^(?:globals|reconciler)\/on-demand\/([a-z0-9]+)\.[cm]?[jt]sx?$/;

const UNSCOPED_USES: Readonly<Record<string, RegExp>> = Object.fromEntries(Object.entries(ON_DEMAND_USES).filter(([name]) => !isScopedGlobal(name)));

function comparablePath(file: string, platform: NodeJS.Platform): string {
  const forward = file.replaceAll("\\", "/");

  return platform === "win32" ? forward.toLowerCase() : forward;
}

function isGateName(name: string): boolean {
  return isOnDemandGlobal(name) || Object.hasOwn(FEATURE_USES, name) || (STYLE_FEATURES as readonly string[]).includes(name);
}

export function onDemandModules(runtimeEntry: string, platform: NodeJS.Platform): CrOnDemandModules {
  const root = `${comparablePath(path.dirname(path.resolve(runtimeEntry)), platform)}/`;
  const insideRuntime = (id: string): string | null => {
    const file = comparablePath(id, platform);

    return file.startsWith(root) ? file.slice(root.length) : null;
  };

  return {
    isRuntime: (id) => insideRuntime(id) !== null,
    gateOf(id) {
      const name = GATE_RE.exec(insideRuntime(id) ?? "")?.[1];

      return name && isGateName(name) ? name : null;
    },
  };
}

function addEveryGlobal(used: Set<string>): void {
  for (const name of ON_DEMAND_GLOBALS) used.add(name);
}

function collectUses(table: Readonly<Record<string, RegExp>>, code: string, used: Set<string>): void {
  for (const [name, uses] of Object.entries(table)) {
    if (!used.has(name) && uses.test(code)) used.add(name);
  }
}

function collectGlobalUses(code: string, used: Set<string>, file: string): void {
  if (UNTRACEABLE_USE.test(code)) {
    addEveryGlobal(used);

    return;
  }

  collectUses(collectScopedUses(code, used, file) ? UNSCOPED_USES : ON_DEMAND_USES, code, used);
}

export function collectOnDemandUses(code: string, used: Set<string>, file = ""): void {
  if (isReactPackageSource(file)) return;

  collectGlobalUses(code, used, file);
  collectUses(FEATURE_USES, code, used);
}

export function onDemandSelection(options: CrGlobalsOptions, isProd: boolean, features: CrFeaturesOptions = {}): CrOnDemandSelection {
  const used = new Set<string>([...(options.include ?? []), ...(features.include ?? []), ...(isProd ? [] : DEVELOPMENT_GLOBALS)]);
  const excluded = new Set<string>([...(options.exclude ?? []), ...(features.exclude ?? [])]);

  return {
    scan(code, file) {
      const before = used.size;
      collectOnDemandUses(code, used, file);

      return used.size !== before;
    },
    require(gates) {
      for (const gate of gates) used.add(gate);
    },
    keeps: (gate) => used.has(gate) && !excluded.has(gate),
  };
}
