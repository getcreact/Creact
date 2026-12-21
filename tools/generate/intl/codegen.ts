import {readFileSync} from "node:fs";

export const LOCALES: readonly string[] = JSON.parse(readFileSync(new URL("locales.json", import.meta.url), "utf8"));

export function intlSource(path: string): string {
  return `compiler/runtime-js/src/globals/intl/${path}`;
}

export function readRepoFile(path: string): string {
  return readFileSync(new URL(`../../../${path}`, import.meta.url), "utf8");
}

export function stringConst(name: string, value: string): string {
  return `export const ${name} = ${JSON.stringify(value)};`;
}

export function intern<T>(list: T[], value: T): number {
  const index = list.indexOf(value);

  return index < 0 ? list.push(value) - 1 : index;
}
