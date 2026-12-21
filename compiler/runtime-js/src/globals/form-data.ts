import {type CrBlob, blobBytes, isBlob} from "./blob.js";
import {type CrFile, fileFromBytes, isFile} from "./blob/file.js";
import {executing, requireArgs, toUSVString} from "./webidl/args.js";
import {internalSlot} from "./webidl/brand.js";
import {defineTag, installMissing} from "./webidl/define.js";
import {type Entry, entryValues, liveIterator, removeEntries, setEntry} from "./webidl/entries.js";

export type CrFormDataValue = string | CrFile;

type CrFormDataEntry = Entry<CrFormDataValue>;

function fileName(value: CrBlob, filename: unknown): string {
  if (filename !== undefined) return toUSVString(filename);

  return isFile(value) ? value.name : "blob";
}

function entryValue(method: string, value: unknown, filename: unknown, argumentCount: number): CrFormDataValue {
  if (!isBlob(value)) {
    if (argumentCount > 2) {
      throw new TypeError(`${executing(method, "FormData")}: parameter 2 is not of type 'Blob'.`);
    }

    return toUSVString(value);
  }

  if (isFile(value) && filename === undefined) return value;

  const lastModified = isFile(value) ? value.lastModified : Date.now();

  return fileFromBytes(blobBytes(value), fileName(value, filename), value.type, lastModified);
}

const entryLists = new WeakMap<object, CrFormDataEntry[]>();

export function formDataEntries(data: unknown): CrFormDataEntry[] {
  return internalSlot(entryLists, data, "a FormData");
}

export class CrFormData {
  constructor(form?: unknown, _submitter?: unknown) {
    if (form !== undefined) {
      throw new TypeError("Failed to construct 'FormData': creact has no DOM form elements; build the FormData with append() (forms submit their own data set)");
    }

    entryLists.set(this, []);
  }

  append(...args: [name: string, value: string | CrBlob, filename?: string]): void {
    const [name, value, filename] = args;
    requireArgs(executing("append", "FormData"), args.length, 2);
    formDataEntries(this).push([toUSVString(name), entryValue("append", value, filename, args.length)]);
  }

  set(...args: [name: string, value: string | CrBlob, filename?: string]): void {
    const [name, value, filename] = args;
    requireArgs(executing("set", "FormData"), args.length, 2);
    setEntry(formDataEntries(this), [toUSVString(name), entryValue("set", value, filename, args.length)]);
  }

  delete(...args: [name: string]): void {
    const [name] = args;
    requireArgs(executing("delete", "FormData"), args.length);
    removeEntries(formDataEntries(this), toUSVString(name));
  }

  get(...args: [name: string]): CrFormDataValue | null {
    const [name] = args;
    requireArgs(executing("get", "FormData"), args.length);
    const key = toUSVString(name);

    return formDataEntries(this).find((entry) => entry[0] === key)?.[1] ?? null;
  }

  getAll(...args: [name: string]): CrFormDataValue[] {
    const [name] = args;
    requireArgs(executing("getAll", "FormData"), args.length);

    return entryValues(formDataEntries(this), toUSVString(name));
  }

  has(...args: [name: string]): boolean {
    const [name] = args;
    requireArgs(executing("has", "FormData"), args.length);
    const key = toUSVString(name);

    return formDataEntries(this).some((entry) => entry[0] === key);
  }

  forEach(callback: (value: CrFormDataValue, key: string, parent: CrFormData) => void, thisArg?: unknown): void {
    if (typeof callback !== "function") {
      throw new TypeError(`${executing("forEach", "FormData")}: The callback provided as parameter 1 is not a function.`);
    }

    for (const [name, value] of liveIterator(formDataEntries(this), (entry) => entry)) callback.call(thisArg, value, name, this);
  }

  entries(): IterableIterator<CrFormDataEntry> {
    return liveIterator(formDataEntries(this), (entry): CrFormDataEntry => [entry[0], entry[1]]);
  }

  keys(): IterableIterator<string> {
    return liveIterator(formDataEntries(this), (entry) => entry[0]);
  }

  values(): IterableIterator<CrFormDataValue> {
    return liveIterator(formDataEntries(this), (entry) => entry[1]);
  }

  [Symbol.iterator](): IterableIterator<CrFormDataEntry> {
    return this.entries();
  }
}

defineTag(CrFormData.prototype, "FormData");

export function isFormData(value: unknown): value is CrFormData {
  return entryLists.has(value as object);
}

export function installFormData(globals: object): void {
  installMissing(globals, {FormData: CrFormData});
}
