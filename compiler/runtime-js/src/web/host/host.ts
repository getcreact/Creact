import {getDocument, getWindow} from "../dom.js";
import type {CrDomWindow} from "../types.js";
import {preferredColorScheme} from "./color-scheme.js";
import {publishTables} from "./globals.js";
import {resolveSettings} from "./settings.js";
import {loadStyleTables} from "./tables.js";
import type {CrHostSettings, CrStyleTables, CrWebHost, CrWebHostOptions} from "./types.js";
import {WebHost} from "./web-host.js";

function loadTables(window: CrDomWindow, options: CrWebHostOptions): Promise<CrStyleTables> {
  return loadStyleTables(window, {
    styles: {table: options.styles, url: options.stylesUrl},
    vars: {table: options.vars, url: options.varsUrl},
    mq: {table: options.mq, url: options.mqUrl},
    keyframes: {table: options.keyframes, url: options.keyframesUrl},
  });
}

function tableCount(table: object): number {
  return Object.keys(table).length;
}

function logStartup(host: CrWebHost, settings: CrHostSettings, tables: CrStyleTables): void {
  host.log(`[host] stage ${settings.width}x${settings.height}, clear ${settings.clearColor}`);
  host.log(`[host] styles=${tableCount(tables.styles)} vars=${tableCount(tables.vars)} mq=${tableCount(tables.mq)} keyframes=${tableCount(tables.keyframes)}`);
  host.log(`[host] ${settings.toggleKey} toggles the debug panel, ?debugpanel=0 hides it, ?scale=1 pins 1x`);
}

export default async function createWebHost(options: CrWebHostOptions = {}): Promise<CrWebHost> {
  const document = getDocument();
  const window = getWindow();
  const settings = resolveSettings(options, window);
  const tables = await loadTables(window, options);
  publishTables(tables, {
    width: settings.width,
    height: settings.height,
    colorScheme: preferredColorScheme(window),
  });

  const host = new WebHost(document, window, options.mount ?? document.body, settings, options, tables);
  logStartup(host, settings, tables);

  return host;
}
