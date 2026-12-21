import {requireArgs} from "./webidl/args.js";
import {installMissing} from "./webidl/define.js";
import {type CrResizableBuffer, isArrayBuffer} from "./structured-clone/buffers.js";
import {Cloner} from "./structured-clone/cloner.js";
import {cloneError, describe} from "./structured-clone/errors.js";

interface CrStructuredCloneOptions {
  readonly transfer?: unknown[];
}

function transferableBuffer(item: unknown, earlier: readonly CrResizableBuffer[]): CrResizableBuffer {
  if (typeof item !== "object" || item === null || !isArrayBuffer(item)) {
    throw cloneError(`Value at transfer list (${describe(item)})`);
  }

  if (earlier.includes(item)) throw cloneError("ArrayBuffer at index is a duplicate and so it");

  if (item.detached) throw cloneError("An ArrayBuffer is detached and");

  return item;
}

function transferList(options: CrStructuredCloneOptions | undefined): CrResizableBuffer[] {
  const list = options?.transfer;
  if (list === undefined || list === null) return [];

  const buffers: CrResizableBuffer[] = [];
  for (const item of Array.from(list as Iterable<unknown>)) buffers.push(transferableBuffer(item, buffers));

  return buffers;
}

export function crStructuredClone(...args: [value: unknown, options?: CrStructuredCloneOptions]): unknown {
  requireArgs("structuredClone", args.length);
  const [value, options] = args;
  const transfers = transferList(options);
  const copy = new Cloner().cloneGraph(value);
  for (const buffer of transfers) buffer.transfer?.();

  return copy;
}

export function installStructuredClone(globals: object): void {
  installMissing(globals, {structuredClone: crStructuredClone});
}
