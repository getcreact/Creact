import type {Declaration} from "lightningcss";

import {cssWideKeywordDeclaration} from "../emit/css-wide-keywords.js";
import {emitDeclaration} from "../emit/declaration.js";
import {NATIVE_KEYS} from "../emit/native-capabilities.js";
import type {CrEmitContext, CrNormalizedStyle, CrStyleValue, CrUnitConverter, CrVarTable} from "../types.js";
import {emitDeferredDeclaration} from "./deferred-declaration.js";
import type {CrDiagnostics} from "./diagnostics.js";
import {getOrInsert} from "../maps.js";
import {resetKeys} from "./property-families.js";
import {declarationProperty, declarationSite} from "./source-sites.js";
import type {CrIsDeferredVar, CrSourceSite} from "./types.js";

export type CrEffectValue = CrStyleValue | null;

type CrDeclarationEffect = ReadonlyMap<string, CrEffectValue>;

interface CrEmitRequest {
  readonly decl: Declaration;
  readonly starting: boolean;
  readonly fileId: string;
  readonly conv: CrUnitConverter;
  readonly vars: CrVarTable;
  readonly isDeferred: CrIsDeferredVar;
}

const NO_EFFECT: CrDeclarationEffect = new Map();

function runtimeGap(key: string): string | null {
  if (key.startsWith("--") || key.startsWith("_")) return null;

  return NATIVE_KEYS.has(key) ? null : "no native subsystem consumes it";
}

export class CrDeclarationEmitter {
  private readonly outputs = new WeakMap<Declaration, Map<CrVarTable, CrNormalizedStyle>>();

  constructor(
    private readonly diagnostics: CrDiagnostics,
    private readonly isRuntimeVar: CrIsDeferredVar,
  ) {}

  effect(request: CrEmitRequest): CrDeclarationEffect {
    const out = this.output(request);
    const wide = cssWideKeywordDeclaration(request.decl);
    if (wide === null && Object.keys(out).length === 0) return NO_EFFECT;

    const effect = new Map<string, CrEffectValue>(Object.entries(out));
    for (const key of resetKeys(wide?.property ?? declarationProperty(request.decl))) {
      if (!effect.has(key)) effect.set(key, null);
    }

    if (!request.starting) return effect;

    return new Map([...effect].map(([key, value]) => [`starting:${key}`, value]));
  }

  private output(request: CrEmitRequest): CrNormalizedStyle {
    const firstEmission = !this.outputs.has(request.decl);
    const byVars = getOrInsert(this.outputs, request.decl, () => new Map());

    const cached = byVars.get(request.vars);
    if (cached) return cached;

    const site = declarationSite(request.decl, request.fileId);
    const context: CrEmitContext = {
      out: {},
      vars: request.vars,
      warn: (message) => this.diagnostics.warn(site, message),
      drop: (category, detail) => {
        if (firstEmission) this.diagnostics.drop(site, category, detail);
      },
      conv: request.conv,
      isRuntimeVar: request.isDeferred,
    };
    if (!emitDeferredDeclaration(request.decl, context, this.isRuntimeVar)) {
      emitDeclaration(request.decl, context);
    }

    byVars.set(request.vars, context.out);
    if (firstEmission) this.reportRuntimeGaps(site, context.out);

    return context.out;
  }

  private reportRuntimeGaps(site: CrSourceSite, out: CrNormalizedStyle): void {
    for (const key of Object.keys(out)) {
      const gap = runtimeGap(key);
      if (gap === null) continue;

      this.diagnostics.notImplemented(site, key, `${key} is compiled but ${gap}, so it has no effect`);
    }
  }
}
