import type {Plugin, ResolvedConfig, ViteDevServer} from "vite";

import {cleanModuleId} from "../module-id.js";
import type {CrResolvedOptions} from "../types.js";
import {buildCssImportOrder, isGlobalCssRequest} from "./css-order.js";
import {devCssOrder} from "./dev-css-graph.js";
import {parseFontFaces} from "./font-face-parse.js";
import {withTrailingSlash} from "./base-url.js";
import {BuildUrlResolver, resolveBuildUrls} from "./font-url-resolver.js";
import type {CrFontFace, CrFontManifest} from "./types.js";

export class FontFaceCollector {
  private readonly sources = new Map<string, CrFontFace[]>();

  ingest(source: string, id: string): void {
    this.sources.set(id, parseFontFaces(source, id));
  }

  remove(id: string): void {
    this.sources.delete(id);
  }

  manifest(order: readonly string[] | null = null): CrFontManifest {
    const ids = order ?? [...this.sources.keys()];

    return {faces: ids.flatMap((id) => this.sources.get(id) ?? [])};
  }
}

function fontManifestSource(manifest: CrFontManifest): string {
  return JSON.stringify(manifest, null, 2);
}

function serveManifest(server: ViteDevServer, fileName: string, collector: FontFaceCollector): void {
  server.middlewares.use(`${withTrailingSlash(server.config.base)}${fileName}`, (_request, response, next) => {
    devCssOrder(server)
      .then((order) => {
        response.setHeader("Content-Type", "application/json");
        response.end(fontManifestSource(collector.manifest(order)));
      })
      .catch(next);
  });
}

export function fontFaceManifestPlugin(options: CrResolvedOptions): Plugin {
  const collector = new FontFaceCollector();
  let config: ResolvedConfig | null = null;

  return {
    name: "vite-plugin-creact:font-faces",

    configResolved(resolved) {
      config = resolved;
    },

    transform(code, id) {
      if (isGlobalCssRequest(id)) collector.ingest(code, cleanModuleId(id));

      return null;
    },

    watchChange(id, change) {
      if (change.event === "delete") collector.remove(cleanModuleId(id));
    },

    configureServer(server) {
      serveManifest(server, options.fontsOutputName, collector);
    },

    generateBundle() {
      if (config?.command !== "build") return;

      const resolver = new BuildUrlResolver(this, config);
      const faces = collector.manifest(buildCssImportOrder(this));
      const manifest = resolveBuildUrls(faces, resolver, (message) => this.warn(message));
      this.emitFile({
        type: "asset",
        fileName: options.fontsOutputName,
        source: fontManifestSource(manifest),
      });
    },
  };
}
