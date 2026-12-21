import {createServer as createHttpServer, type Server} from "node:http";
import type {AddressInfo} from "node:net";
import {mkdirSync, mkdtempSync, realpathSync, rmSync, writeFileSync} from "node:fs";
import {tmpdir} from "node:os";
import path from "node:path";
import {build, createServer, type InlineConfig, type Rollup, type ViteDevServer} from "vite";

import creact from "../../src/index";
import type {CrPluginOptions} from "../../src/types";
import {TEST_OPTIONS} from "./options";

export const RUNTIME_ENTRY = path.resolve(__dirname, "../../../runtime-js/src/index.ts");

export interface CrBuiltProject {
  code: string;
  styles: Record<string, Record<string, unknown>>;
  mq: Record<string, Record<string, Record<string, unknown>>>;
  vars: Record<string, string>;
  keyframes: Record<string, unknown>;
}

export function writeProject(files: Record<string, string>): string {
  const dir = realpathSync.native(mkdtempSync(path.join(tmpdir(), "creact-vite-")));
  for (const [name, content] of Object.entries(files)) {
    const file = path.join(dir, name);
    mkdirSync(path.dirname(file), {recursive: true});
    writeFileSync(file, content);
  }

  return dir;
}

export function removeProject(dir: string): void {
  rmSync(dir, {recursive: true, force: true});
}

export async function withProject<T>(files: Record<string, string>, run: (dir: string) => Promise<T>): Promise<T> {
  const dir = writeProject(files);
  try {
    return await run(dir);
  } finally {
    removeProject(dir);
  }
}

function projectConfig(dir: string, options: CrPluginOptions, extra: InlineConfig): InlineConfig {
  return {
    root: dir,
    configFile: false,
    logLevel: "silent",
    plugins: [creact({runtimeJsEntry: RUNTIME_ENTRY, ...options})],
    ...extra,
    build: {write: false, rollupOptions: {input: path.join(dir, "main.ts")}, ...extra.build},
  };
}

function assetJson(output: Rollup.RollupOutput, fileName: string): Record<string, never> {
  const asset = output.output.find((o) => o.fileName === fileName);
  if (asset?.type !== "asset") throw new Error(`missing asset ${fileName}`);

  return JSON.parse(String(asset.source));
}

export async function buildProject(files: Record<string, string>, options: CrPluginOptions = {}, extra: InlineConfig = {}): Promise<CrBuiltProject> {
  return withProject(files, async (dir) => {
    const result = await build(projectConfig(dir, options, extra));
    const output = (Array.isArray(result) ? result[0] : result) as Rollup.RollupOutput;
    const chunk = output.output.find((o) => o.type === "chunk");

    return {
      code: chunk?.type === "chunk" ? chunk.code : "",
      styles: assetJson(output, TEST_OPTIONS.styleOutputName),
      mq: assetJson(output, TEST_OPTIONS.mqOutputName),
      vars: assetJson(output, TEST_OPTIONS.varsOutputName),
      keyframes: assetJson(output, TEST_OPTIONS.keyframesOutputName),
    };
  });
}

export interface CrDevServer {
  server: ViteDevServer;
  origin: string;
  close: () => Promise<void>;
}

function listenOnFreePort(http: Server): Promise<number> {
  return new Promise((resolve, reject) => {
    http.once("error", reject);
    http.listen(0, "127.0.0.1", () => resolve((http.address() as AddressInfo).port));
  });
}

export async function startDevServer(dir: string, options: CrPluginOptions = {}, extra: InlineConfig = {}): Promise<CrDevServer> {
  const server = await createServer({
    ...projectConfig(dir, options, extra),
    server: {middlewareMode: true, hmr: false, watch: null},
  });
  const http = createHttpServer(server.middlewares);
  const port = await listenOnFreePort(http);
  const close = async (): Promise<void> => {
    await new Promise<void>((resolve) => http.close(() => resolve()));
    await server.close();
  };

  return {server, origin: `http://127.0.0.1:${port}`, close};
}
