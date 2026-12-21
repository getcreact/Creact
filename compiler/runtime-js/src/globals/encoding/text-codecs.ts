import {executing} from "../webidl/args.js";
import {bufferSourceView} from "../webidl/bytes.js";
import {defineTag, installMissing} from "../webidl/define.js";
import {ASCII_WHITESPACE} from "./ascii-whitespace.js";
import {createDecoder} from "./decoders.js";
import {StringSink} from "./string-sink.js";
import type {Decoder, EncodingName} from "./types.js";
import {scalarAt, scalarSize, scalarUnits, utf8Encode, writeUtf8} from "./utf8.js";

const LABELS = new Map<string, EncodingName>();

function addLabels(name: EncodingName, labels: string): void {
  for (const label of labels.split(" ")) LABELS.set(label, name);
}

addLabels("utf-8", "unicode-1-1-utf-8 unicode11utf8 unicode20utf8 utf-8 utf8 x-unicode20utf8");
addLabels("utf-16le", "csunicode iso-10646-ucs-2 ucs-2 unicode unicodefeff utf-16 utf-16le");
addLabels("utf-16be", "unicodefffe utf-16be");
addLabels(
  "windows-1252",
  "ansi_x3.4-1968 ascii cp1252 cp819 csisolatin1 ibm819 iso-8859-1 iso-ir-100 iso8859-1 iso88591 iso_8859-1 iso_8859-1:1987 l1 latin1 us-ascii windows-1252 x-cp1252",
);

function toBytes(input: unknown): Uint8Array {
  if (input === undefined) return new Uint8Array(0);

  if (input instanceof Uint8Array) return input;

  const view = bufferSourceView(input);
  if (view) return view;

  if (Object.prototype.toString.call(input) === "[object SharedArrayBuffer]") {
    return new Uint8Array(input as ArrayBuffer);
  }

  throw new TypeError("Failed to execute 'decode' on 'TextDecoder': The provided value is not of type '(ArrayBuffer or ArrayBufferView)'.");
}

function encodingFor(label: unknown): EncodingName | undefined {
  return LABELS.get(String(label).replace(ASCII_WHITESPACE, "").toLowerCase());
}

function hideProperty(target: object, key: string): void {
  Object.defineProperty(target, key, {enumerable: false});
}

interface CrTextDecoderOptions {
  fatal?: boolean;
  ignoreBOM?: boolean;
}

export class CrTextDecoder {
  readonly encoding: EncodingName;
  readonly fatal: boolean;
  readonly ignoreBOM: boolean;
  private readonly decoder: Decoder;
  private bomDone = false;
  private streaming = false;

  constructor(label: string = "utf-8", options?: CrTextDecoderOptions) {
    const encoding = encodingFor(label);
    if (!encoding) {
      throw new RangeError(`Failed to construct 'TextDecoder': The encoding label provided ('${label}') is invalid.`);
    }

    this.encoding = encoding;
    this.fatal = Boolean(options?.fatal);
    this.ignoreBOM = Boolean(options?.ignoreBOM);
    this.decoder = createDecoder(encoding);
    hideProperty(this, "decoder");
    hideProperty(this, "bomDone");
    hideProperty(this, "streaming");
  }

  decode(input?: unknown, options?: {stream?: boolean}): string {
    const bytes = toBytes(input);
    if (!this.streaming) {
      this.decoder.reset();
      this.bomDone = false;
    }
    const stream = Boolean(options?.stream);
    this.streaming = stream;
    const out = new StringSink(bytes.length);
    if (!this.decoder.decode(bytes, out, !stream, this.fatal)) {
      this.streaming = false;
      throw new TypeError(`The encoded data was not valid for encoding ${this.encoding}`);
    }

    return this.stripBom(out.finish());
  }

  private stripBom(text: string): string {
    if (this.bomDone || text.length === 0) return text;

    this.bomDone = true;

    return !this.ignoreBOM && text.charCodeAt(0) === 0xfeff && this.encoding !== "windows-1252" ? text.slice(1) : text;
  }
}

defineTag(CrTextDecoder.prototype, "TextDecoder");

export class CrTextEncoder {
  get encoding(): "utf-8" {
    return "utf-8";
  }

  encode(input: string = ""): Uint8Array {
    return utf8Encode(String(input));
  }

  encodeInto(source: string, dest: Uint8Array): {read: number; written: number} {
    if (!(dest instanceof Uint8Array)) {
      throw new TypeError(`${executing("encodeInto", "TextEncoder")}: parameter 2 is not of type 'Uint8Array'.`);
    }

    const text = String(source);
    let read = 0;
    let written = 0;
    while (read < text.length) {
      const unit = text.charCodeAt(read);
      if (unit < 0x80) {
        if (written === dest.length) break;

        dest[written++] = unit;
        read++;
        continue;
      }
      const codePoint = scalarAt(text, read);
      if (written + scalarSize(codePoint) > dest.length) break;

      written = writeUtf8(dest, written, codePoint);
      read += scalarUnits(codePoint);
    }

    return {read, written};
  }
}

defineTag(CrTextEncoder.prototype, "TextEncoder");

export function installEncoding(globals: object): void {
  installMissing(globals, {TextEncoder: CrTextEncoder, TextDecoder: CrTextDecoder});
}
