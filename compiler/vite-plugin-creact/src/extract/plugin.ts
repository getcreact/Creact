import type {Plugin, Rollup, ViteDevServer} from "vite";

import type {StyleAccumulator} from "./accumulator.js";
import {cleanModuleId} from "../module-id.js";
import {buildCssImportOrder, isGlobalCssRequest} from "./css-order.js";
import {devCssOrder} from "./dev-css-graph.js";
import {withTrailingSlash} from "./base-url.js";
import {styleOutputFiles, styleOutputNames} from "./output.js";
import type {CrResolvedOptions} from "../types.js";

function serveTables(server: ViteDevServer, options: CrResolvedOptions, accumulator: StyleAccumulator): void {
  const base = withTrailingSlash(server.config.base);
  for (const name of styleOutputNames(options)) {
    server.middlewares.use(`${base}${name}`, (_request, response, next) => {
      devCssOrder(server)
        .then((order) => {
          accumulator.setOrder(order);
          const file = styleOutputFiles(accumulator, options).find((output) => output.fileName === name);
          accumulator.flushSummary();
          response.setHeader("Content-Type", "application/json");
          response.end(file?.source ?? "{}");
        })
        .catch(next);
    });
  }
}

function emitTables(context: Rollup.PluginContext, options: CrResolvedOptions, accumulator: StyleAccumulator): void {
  accumulator.setOrder(buildCssImportOrder(context));
  for (const file of styleOutputFiles(accumulator, options)) {
    context.emitFile({type: "asset", fileName: file.fileName, source: file.source});
  }

  accumulator.flushSummary();
  const failure = accumulator.errorSummary();
  if (failure) context.error(`[creact] ${failure}`);
}

export function styleExtractorPlugin(options: CrResolvedOptions, accumulator: StyleAccumulator): Plugin {
  let isBuild = false;

  return {
    name: "vite-plugin-creact:style-extractor",

    config() {
      return {define: {__CREACT_DEV_OVERLAY__: JSON.stringify(options.diagnostics.overlay)}};
    },

    configResolved(config) {
      isBuild = config.command === "build";
      accumulator.setLogger(config.logger);
      accumulator.setRoot(config.root);
    },

    transform(code, id) {
      if (!isGlobalCssRequest(id)) return null;

      accumulator.ingest(code, cleanModuleId(id));

      return {code: "", map: null};
    },

    watchChange(id, change) {
      if (change.event === "delete") accumulator.remove(cleanModuleId(id));
    },

    handleHotUpdate(update) {
      if (!isGlobalCssRequest(update.file)) return;

      update.server.ws.send({type: "full-reload", path: "*"});

      return [];
    },

    configureServer(server) {
      serveTables(server, options, accumulator);
    },

    generateBundle() {
      if (isBuild) emitTables(this, options, accumulator);
    },
  };
}
