import {SEP, UNITS, WIDTHS} from "./constants.ts";

export function joinList(list: readonly string[]): string {
  for (const item of list) {
    if (item.includes(SEP)) throw new Error(`separator in ${item}`);
    if (item.startsWith("^") || item.startsWith("~")) throw new Error(`marker at start of ${item}`);
  }

  return list.join(SEP);
}

function packList(list: readonly string[]): string {
  joinList(list);

  return list
    .map((item, i) => {
      const previous = list.lastIndexOf(item, i - 1);
      if (i === 0 || previous < 0) return item;
      const reference = `^${(i - previous).toString(36)}`;

      return reference.length < item.length ? reference : item;
    })
    .join(SEP);
}

export function diffList(list: readonly string[], base: readonly string[], packed: string): string {
  if (list.length !== base.length) return packed;
  const changes = list.flatMap((value, i) => (value === base[i] ? [] : [`${i.toString(36)}:${value}`]));
  const sparse = `~${changes.join(SEP)}`;

  return sparse.length < packed.length ? sparse : packed;
}

function compressBlocks(list: readonly string[], blockSize: number): string[] {
  const out: string[] = [];
  for (let i = 0; i < list.length; i += blockSize) {
    const block = list.slice(i, i + blockSize);
    const previous = list.slice(i - blockSize, i);
    if ((i / blockSize) % 3 !== 0 && block.join(SEP) === previous.join(SEP)) out.push("=");
    else out.push(...block);
  }

  return out;
}

export function packField(field: string, list: readonly string[]): string {
  return packList(field === "rt" ? compressBlocks(list, list.length / (UNITS.length * WIDTHS.length)) : list);
}
