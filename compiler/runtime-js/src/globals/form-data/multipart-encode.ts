import {blobBytes} from "../blob.js";
import type {CrFile} from "../blob/file.js";
import {utf8Encode} from "../encoding/utf8.js";
import {type CrFormData, formDataEntries} from "../form-data.js";
import {concatBytes, randomBytes} from "../webidl/bytes.js";

const BOUNDARY_CHARACTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

const CRLF = utf8Encode("\r\n");

interface CrMultipartBody {
  readonly body: Uint8Array;
  readonly contentType: string;
}

function randomBoundary(): string {
  const suffix = Array.from(randomBytes(16), (byte) => BOUNDARY_CHARACTERS[byte % BOUNDARY_CHARACTERS.length]);

  return `----creactFormBoundary${suffix.join("")}`;
}

function normalizeLineBreaks(text: string): string {
  return text.replace(/\r\n|\r|\n/g, "\r\n");
}

function escapeParameter(text: string): string {
  return text.replace(/\n/g, "%0A").replace(/\r/g, "%0D").replace(/"/g, "%22");
}

function dispositionLine(boundary: string, name: string): string {
  return `--${boundary}\r\nContent-Disposition: form-data; name="${escapeParameter(normalizeLineBreaks(name))}"`;
}

function stringPart(boundary: string, name: string, value: string): Uint8Array {
  return utf8Encode(`${dispositionLine(boundary, name)}\r\n\r\n${normalizeLineBreaks(value)}\r\n`);
}

function filePart(boundary: string, name: string, file: CrFile): Uint8Array[] {
  const filename = `; filename="${escapeParameter(file.name)}"`;
  const type = `Content-Type: ${file.type || "application/octet-stream"}`;

  return [utf8Encode(`${dispositionLine(boundary, name)}${filename}\r\n${type}\r\n\r\n`), blobBytes(file), CRLF];
}

export default function encodeMultipart(data: CrFormData, boundary: string = randomBoundary()): CrMultipartBody {
  const chunks: Uint8Array[] = [];
  for (const [name, value] of formDataEntries(data)) {
    if (typeof value === "string") chunks.push(stringPart(boundary, name, value));
    else chunks.push(...filePart(boundary, name, value));
  }
  chunks.push(utf8Encode(`--${boundary}--\r\n`));

  return {body: concatBytes(chunks), contentType: `multipart/form-data; boundary=${boundary}`};
}
