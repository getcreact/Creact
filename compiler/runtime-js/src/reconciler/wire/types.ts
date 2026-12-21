import type {RING_ENGINE_SURFACE} from "./opcodes.js";

type CrRingFieldName = (typeof RING_ENGINE_SURFACE)[keyof typeof RING_ENGINE_SURFACE];

export type CrRingCapableEngine = Partial<Record<CrRingFieldName, unknown>>;

export interface CrRingSurface {
  ring: ArrayBufferLike;
  dataBase: number;
  capacity: number;
  wireVersion: unknown;
  vocabVersion: unknown;
  flush: ((byteLength: number) => number) | null;
  putUtf8: CrNativeUtf8Put | null;
}

export interface CrRingStats {
  bytesWritten: number;

  flushes: number;

  commands: number;

  defines: number;

  overflowFlushes: number;

  failedFlushes: number;

  tableResets: number;
}

export interface CrJsonTreeOps {
  setProps(handle: number, propsJson: string): void;

  destroyPrimitive(handle: number): void;

  appendChild(parent: number, child: number): void;

  removeChild(parent: number, child: number): void;

  insertBefore(parent: number, child: number, before: number): void;

  setRoot(handle: number): void;
}

export type CrPropsStringifier = (props: Record<string, unknown>) => string;

export interface CrUtf8Encoder {
  encodeInto(source: string, destination: Uint8Array): {written?: number};
}

export type CrUtf8Writer = (text: string, out: Uint8Array, at: number) => number;

export type CrNativeUtf8Put = (byteOffset: number, text: string) => number;
