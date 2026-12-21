import {type CrBlob, blobBytes, blobFromBytes, isBlob} from "../blob.js";
import {fileFromBytes, isFile} from "../blob/file.js";
import {CrDOMException} from "../dom-exception.js";
import {BUILTIN, brand} from "../webidl/brand.js";
import {defineHidden, isPlatformObject} from "../webidl/define.js";
import {brandOf} from "./brands.js";
import {cloneError, describe} from "./errors.js";

type CrPropertyBag = Record<string | number, unknown>;

type CrViewConstructor = new (buffer: ArrayBuffer, byteOffset: number, length: number) => object;

const ERROR_TYPES: Readonly<Record<string, ErrorConstructor>> = {
  Error,
  EvalError,
  RangeError,
  ReferenceError,
  SyntaxError,
  TypeError,
  URIError,
};

function errorTypeNamed(name: string): ErrorConstructor {
  return Object.prototype.hasOwnProperty.call(ERROR_TYPES, name) ? ERROR_TYPES[name] : Error;
}

function isError(value: object): value is Error {
  return value instanceof Error || Object.prototype.toString.call(value) === "[object Error]";
}

function ownDataValue(value: object, key: string): {readonly value: unknown} | undefined {
  const descriptor = Object.getOwnPropertyDescriptor(value, key);

  return descriptor && "value" in descriptor ? {value: descriptor.value} : undefined;
}

export class Cloner {
  private readonly memory = new Map<object, unknown>();
  private readonly pending: (() => void)[] = [];

  cloneGraph(value: unknown): unknown {
    const copy = this.clone(value);
    for (let fill = this.pending.pop(); fill; fill = this.pending.pop()) fill();

    return copy;
  }

  clone(value: unknown): unknown {
    if (typeof value === "symbol" || typeof value === "function") throw cloneError(describe(value));

    if (typeof value !== "object" || value === null) return value;

    const seen = this.memory.get(value);
    if (seen !== undefined || this.memory.has(value)) return seen;

    const copy = this.shallowCopy(value);
    this.memory.set(value, copy);

    return copy;
  }

  cloneMap(value: Map<unknown, unknown>): Map<unknown, unknown> {
    const copy = new Map<unknown, unknown>();
    this.pending.push(() => {
      const entries = Array.from(Map.prototype.entries.call(value));
      for (const [key, entry] of entries) copy.set(this.clone(key), this.clone(entry));
    });

    return copy;
  }

  cloneSet(value: Set<unknown>): Set<unknown> {
    const copy = new Set<unknown>();
    this.pending.push(() => {
      const members = Array.from(Set.prototype.values.call(value));
      for (const member of members) copy.add(this.clone(member));
    });

    return copy;
  }

  private shallowCopy(value: object): unknown {
    if (ArrayBuffer.isView(value)) return this.cloneView(value);

    if (isBlob(value)) return cloneBlob(value);

    if (value instanceof CrDOMException) return new CrDOMException(value.message, value.name);

    if (isPlatformObject(value)) throw cloneError(describe(value));

    const found = brandOf(value);
    if (found === undefined) return isError(value) ? this.cloneError(value) : this.cloneContainer(value);

    if (found.copy === undefined) throw cloneError(describe(value));

    return found.copy(this, value);
  }

  private cloneView(value: ArrayBufferView): object {
    const buffer = this.clone(value.buffer) as ArrayBuffer;
    const tag = brand(BUILTIN.typedTag, value);
    if (typeof tag !== "string") return new DataView(buffer, value.byteOffset, value.byteLength);

    const TypedArray = (globalThis as unknown as Record<string, CrViewConstructor>)[tag];
    const length = (value as unknown as {length: number}).length;

    return new TypedArray(buffer, value.byteOffset, length);
  }

  private cloneContainer(value: object): object {
    const copy = (Array.isArray(value) ? new Array(value.length) : {}) as CrPropertyBag;
    this.pending.push(() => this.copyProperties(value as CrPropertyBag, copy));

    return copy;
  }

  private cloneError(value: Error): Error {
    const ErrorType = errorTypeNamed(String(value.name));
    const message = ownDataValue(value, "message");
    const copy = message ? new ErrorType(String(message.value)) : new ErrorType();
    const stack = (value as {stack?: unknown}).stack;
    if (typeof stack === "string") defineHidden(copy, "stack", stack);

    const cause = ownDataValue(value, "cause");
    if (cause) this.pending.push(() => defineHidden(copy, "cause", this.clone(cause.value)));

    return copy;
  }

  private copyProperties(from: CrPropertyBag, to: CrPropertyBag): void {
    for (const key of Object.keys(from)) {
      if (Object.prototype.propertyIsEnumerable.call(from, key)) to[key] = this.clone(from[key]);
    }
  }
}

function cloneBlob(blob: CrBlob): CrBlob {
  const bytes = blobBytes(blob);
  if (!isFile(blob)) return blobFromBytes(bytes, blob.type);

  return fileFromBytes(bytes, blob.name, blob.type, blob.lastModified);
}
