import {adoptBytes, type CrBlobOptions, type CrBlobPart, CrBlob} from "../blob.js";
import {constructing, requireArgs, toUSVString} from "../webidl/args.js";
import {internalSlot} from "../webidl/brand.js";
import {defineTag} from "../webidl/define.js";

interface CrFileOptions extends CrBlobOptions {
  readonly lastModified?: number;
}

interface FileMeta {
  readonly name: string;
  readonly lastModified: number;
}

const fileData = new WeakMap<object, FileMeta>();

function fileMeta(file: unknown): FileMeta {
  return internalSlot(fileData, file, "a File");
}

function lastModifiedOf(options: CrFileOptions | undefined): number {
  return options?.lastModified === undefined ? Date.now() : Math.trunc(Number(options.lastModified)) || 0;
}

export class CrFile extends CrBlob {
  constructor(...args: [parts: Iterable<CrBlobPart>, name: string, options?: CrFileOptions]) {
    requireArgs(constructing("File"), args.length, 2);
    const [parts, name, options] = args;
    super(parts, options);
    fileData.set(this, {name: toUSVString(name), lastModified: lastModifiedOf(options)});
  }

  get name(): string {
    return fileMeta(this).name;
  }

  get lastModified(): number {
    return fileMeta(this).lastModified;
  }

  get webkitRelativePath(): string {
    return "";
  }
}

defineTag(CrFile.prototype, "File");

export function fileFromBytes(bytes: Uint8Array, name: string, type: string, lastModified: number): CrFile {
  return adoptBytes(new CrFile([], name, {lastModified}), bytes, type);
}

export function isFile(value: unknown): value is CrFile {
  return fileData.has(value as object);
}
