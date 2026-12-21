import {decode, paddedTo4} from "../../../compiler/runtime-js/tests/support/ring-decoder.js";
import {RingEngineMock} from "../../../compiler/runtime-js/tests/support/ring.js";

enum RecordKind {
  DeliveredFrame = "F",
  RejectedFrame = "X",
  JsonOperation = "J",
}

interface TranscriptRecord {
  readonly kind: RecordKind;
  readonly argument: number;
  readonly bytes: Uint8Array;
}

const RECORD_HEADER_BYTES = 12;

export class TranscriptEngine extends RingEngineMock {
  readonly records: TranscriptRecord[] = [];

  get rejectedFrames(): number {
    return this.records.filter((record) => record.kind === RecordKind.RejectedFrame).length;
  }

  flush = (byteCount: number): number => {
    const bytes = this.captureFlush(byteCount);
    const commands = decode(bytes);
    const rejected = commands.find((command) => this.takeRejection(command));
    if (rejected === undefined) {
      this.records.push({kind: RecordKind.DeliveredFrame, argument: 0, bytes});

      return commands.length;
    }

    this.records.push({kind: RecordKind.RejectedFrame, argument: rejected.offset, bytes});

    return -1 - rejected.offset;
  };

  setProps = (handle: number, json: string): void => this.jsonOperation(`P\t${handle}\t${json}`);

  appendChild = (parent: number, child: number): void => this.jsonOperation(`A\t${parent}\t${child}`);

  removeChild = (parent: number, child: number): void => this.jsonOperation(`R\t${parent}\t${child}`);

  insertBefore = (parent: number, child: number, before: number): void => this.jsonOperation(`I\t${parent}\t${child}\t${before}`);

  destroyPrimitive = (handle: number): void => this.jsonOperation(`D\t${handle}`);

  setRoot = (handle: number): void => this.jsonOperation(`T\t${handle}`);

  serialize(): Uint8Array {
    const total = this.records.reduce((sum, record) => sum + RECORD_HEADER_BYTES + paddedTo4(record.bytes.byteLength), 0);
    const out = new Uint8Array(total);
    const view = new DataView(out.buffer);
    let offset = 0;
    for (const record of this.records) {
      view.setUint32(offset, record.kind.charCodeAt(0), true);
      view.setUint32(offset + 4, record.argument, true);
      view.setUint32(offset + 8, record.bytes.byteLength, true);
      out.set(record.bytes, offset + RECORD_HEADER_BYTES);
      offset += RECORD_HEADER_BYTES + paddedTo4(record.bytes.byteLength);
    }

    return out;
  }

  private jsonOperation(line: string): void {
    this.records.push({kind: RecordKind.JsonOperation, argument: 0, bytes: new TextEncoder().encode(line)});
  }
}
