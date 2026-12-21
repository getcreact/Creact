import type {CrStyleTable} from "../../reconciler/style/types.js";
import type {CrKeyframesTable} from "../css/keyframes.js";
import type {CrDomWindow} from "../types.js";
import type {CrMediaQueryTable, CrStyleTables, CrVarsTable} from "./types.js";

interface CrTableSource<T> {
  readonly table?: T;
  readonly url?: string | null;
}

export interface CrTableSources {
  readonly styles: CrTableSource<CrStyleTable>;
  readonly vars: CrTableSource<CrVarsTable>;
  readonly mq: CrTableSource<CrMediaQueryTable>;
  readonly keyframes: CrTableSource<CrKeyframesTable>;
}

async function fetchTable<T extends object>(window: CrDomWindow, url: string): Promise<T> {
  try {
    const response = await window.fetch(url);
    if (!response.ok) {
      console.warn(`creact/web: ${url} -> HTTP ${response.status}, using empty table`);

      return {} as T;
    }

    const text = await response.text();

    return (text.trim() ? JSON.parse(text) : {}) as T;
  } catch (error) {
    console.warn(`creact/web: failed to load ${url}`, error);

    return {} as T;
  }
}

async function loadTable<T extends object>(window: CrDomWindow, source: CrTableSource<T>, defaultUrl: string): Promise<T> {
  if (source.table) return source.table;

  if (source.url === null) return {} as T;

  return fetchTable<T>(window, source.url ?? defaultUrl);
}

export async function loadStyleTables(window: CrDomWindow, sources: CrTableSources): Promise<CrStyleTables> {
  const [styles, vars, mq, keyframes] = await Promise.all([
    loadTable(window, sources.styles, "/creact-styles.json"),
    loadTable(window, sources.vars, "/creact-vars.json"),
    loadTable(window, sources.mq, "/creact-styles-mq.json"),
    loadTable(window, sources.keyframes, "/creact-keyframes.json"),
  ]);

  return {styles, vars, mq, keyframes};
}
