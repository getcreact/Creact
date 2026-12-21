import {createHash} from "node:crypto";
import {existsSync, readdirSync} from "node:fs";
import path from "node:path";
import type {ResolvedConfig, Rollup} from "vite";

import {withBase} from "./base-url.js";
import type {CrFontFace, CrFontFaceSource, CrFontManifest} from "./types.js";

const ASSET_PLACEHOLDER = /__VITE_ASSET__([\w$]+)__(?:\$_(.*?)__)?/g;

const PUBLIC_ASSET_PLACEHOLDER = /__VITE_PUBLIC_ASSET__([a-z\d]{8})__/g;

function publicUrlHash(url: string): string {
  return createHash("sha256").update(url).digest("hex").substring(0, 8);
}

function listFiles(directory: string, prefix = ""): string[] {
  return readdirSync(directory, {withFileTypes: true}).flatMap((entry) => {
    const relative = `${prefix}/${entry.name}`;
    if (entry.isDirectory()) return listFiles(path.join(directory, entry.name), relative);

    return entry.isFile() ? [relative] : [];
  });
}

function readPublicUrls(directory: string): Map<string, string> {
  const urls = new Map<string, string>();
  if (!directory || !existsSync(directory)) return urls;

  for (const file of listFiles(directory)) {
    urls.set(publicUrlHash(file), file);
    urls.set(publicUrlHash(encodeURI(file)), file);
  }

  return urls;
}

function replaceEvery(text: string, pattern: RegExp, replacement: (match: RegExpMatchArray) => string | null): string | null {
  let replaced = "";
  let end = 0;
  for (const match of text.matchAll(pattern)) {
    const value = replacement(match);
    if (value === null) return null;

    replaced += text.slice(end, match.index) + value;
    end = match.index + match[0].length;
  }

  return replaced + text.slice(end);
}

export class BuildUrlResolver {
  private publicUrls: Map<string, string> | null = null;

  constructor(
    private readonly context: Pick<Rollup.PluginContext, "getFileName">,
    private readonly config: Pick<ResolvedConfig, "base" | "publicDir">,
  ) {}

  resolve(url: string): string | null {
    const bundled = this.resolveBundledAssets(url);

    return bundled === null ? null : this.resolvePublicAssets(bundled);
  }

  private resolveBundledAssets(url: string): string | null {
    return replaceEvery(url, ASSET_PLACEHOLDER, ([, referenceId, postfix = ""]) => {
      const fileName = this.bundledFileName(referenceId);

      return fileName === null ? null : withBase(this.config.base, fileName + postfix);
    });
  }

  private resolvePublicAssets(url: string): string | null {
    return replaceEvery(url, PUBLIC_ASSET_PLACEHOLDER, ([, hash]) => {
      const publicUrl = this.publicUrlMap().get(hash);

      return publicUrl === undefined ? null : withBase(this.config.base, publicUrl);
    });
  }

  private bundledFileName(referenceId: string): string | null {
    try {
      return this.context.getFileName(referenceId);
    } catch {
      return null;
    }
  }

  private publicUrlMap(): Map<string, string> {
    this.publicUrls ??= readPublicUrls(this.config.publicDir);

    return this.publicUrls;
  }
}

function builtSource(face: CrFontFace, source: CrFontFaceSource, resolver: BuildUrlResolver, warn: (message: string) => void): CrFontFaceSource | null {
  if (!("url" in source)) return source;

  const url = resolver.resolve(source.url);
  if (url !== null) return {url};

  warn(`@font-face "${face.family}": src entry ${source.url} skipped, its built URL could not be resolved`);

  return null;
}

function builtFace(face: CrFontFace, resolver: BuildUrlResolver, warn: (message: string) => void): CrFontFace {
  const src = face.src.map((source) => builtSource(face, source, resolver, warn)).filter((source) => source !== null);

  return {...face, src};
}

export function resolveBuildUrls(manifest: CrFontManifest, resolver: BuildUrlResolver, warn: (message: string) => void): CrFontManifest {
  const faces = manifest.faces.map((face) => builtFace(face, resolver, warn));

  return {faces: faces.filter((face) => face.src.length > 0)};
}
