import {blobBytes, CrBlob} from "../blob.js";

interface CrStartController {
  enqueue(chunk: Uint8Array): void;
  close(): void;
}

type CrReadableStreamConstructor = new (source: {start(controller: CrStartController): void}) => unknown;

function streamBlob(ReadableStream: CrReadableStreamConstructor, blob: CrBlob): unknown {
  const bytes = blobBytes(blob).slice();

  return new ReadableStream({
    start(controller): void {
      if (bytes.length > 0) controller.enqueue(bytes);
      controller.close();
    },
  });
}

export default function defineBlobStream(): void {
  const ReadableStream = (globalThis as {ReadableStream?: CrReadableStreamConstructor}).ReadableStream;
  if (typeof ReadableStream !== "function" || Object.prototype.hasOwnProperty.call(CrBlob.prototype, "stream")) return;

  Object.defineProperty(CrBlob.prototype, "stream", {
    configurable: true,
    writable: true,
    value(this: CrBlob): unknown {
      return streamBlob(ReadableStream, this);
    },
  });
}
