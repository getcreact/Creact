import {describe, expect, test} from "bun:test";

import {blobBytes, CrBlob} from "../src/globals/blob.js";
import {CrFile} from "../src/globals/blob/file.js";
import {utf8Decode} from "../src/globals/encoding/decoders.js";
import {utf8Encode} from "../src/globals/encoding/utf8.js";
import {CrFormData} from "../src/globals/form-data.js";
import encodeMultipart from "../src/globals/form-data/multipart-encode.js";
import parseMultipart from "../src/globals/form-data/multipart-parse.js";

function roundTrip(data: CrFormData, boundary?: string): CrFormData {
  const {body, contentType} = encodeMultipart(data, boundary);

  return parseMultipart(body, contentType);
}

function parsedFile(data: CrFormData, name: string): CrFile {
  const value = data.get(name);
  if (!(value instanceof CrFile)) throw new Error(`expected a File under ${name}`);

  return value;
}

describe("encodeMultipart", () => {
  test("names the boundary in the content type", () => {
    expect(encodeMultipart(new CrFormData(), "XyZ").contentType).toBe("multipart/form-data; boundary=XyZ");
  });

  test("escapes names and filenames and normalises line breaks the way the spec says", () => {
    const data = new CrFormData();
    data.append('na"me', "line1\nline2");
    data.append("f", new CrBlob(["abc"], {type: "text/plain"}), "a\r.txt");
    data.append("g", new CrBlob([new Uint8Array([0, 255])]));
    expect(utf8Decode(encodeMultipart(data, "XyZ").body)).toBe(
      "--XyZ\r\n" +
        'Content-Disposition: form-data; name="na%22me"\r\n\r\nline1\r\nline2\r\n' +
        "--XyZ\r\n" +
        'Content-Disposition: form-data; name="f"; filename="a%0D.txt"\r\nContent-Type: text/plain\r\n\r\nabc\r\n' +
        "--XyZ\r\n" +
        'Content-Disposition: form-data; name="g"; filename="blob"\r\nContent-Type: application/octet-stream\r\n\r\n\u0000\ufffd\r\n' +
        "--XyZ--\r\n",
    );
  });

  test("encodes an empty form data as just the closing delimiter", () => {
    expect(Array.from(encodeMultipart(new CrFormData(), "b").body)).toEqual(Array.from(utf8Encode("--b--\r\n")));
  });

  test("picks a random creact boundary by default", () => {
    const first = encodeMultipart(new CrFormData()).contentType;
    expect(first).toMatch(/^multipart\/form-data; boundary=----creactFormBoundary[A-Za-z0-9]{16}$/);
    expect(first).not.toBe(encodeMultipart(new CrFormData()).contentType);
  });
});

describe("encodeMultipart round trips through parseMultipart", () => {
  test("string values in order", () => {
    const data = new CrFormData();
    data.append("a", "héllo");
    data.append("a", "2");
    expect(roundTrip(data).getAll("a")).toEqual(["héllo", "2"]);
  });

  test("a file with its name, type and bytes", async () => {
    const data = new CrFormData();
    data.append("f", new CrBlob([new Uint8Array([1, 2, 3])], {type: "application/x-thing"}), "f.bin");
    const file = parsedFile(roundTrip(data), "f");
    expect([file.name, file.type]).toEqual(["f.bin", "application/x-thing"]);
    expect([...(await file.bytes())]).toEqual([1, 2, 3]);
  });

  test("names with quotes, line breaks and backslashes", () => {
    const names = ['say "hi"', "two\r\nlines", "back\\slash", "ends\\", 'slash\\"quote'];
    const data = new CrFormData();

    for (const name of names) {
      data.append(name, "x");
    }

    expect([...roundTrip(data).keys()]).toEqual(names);
  });

  test("a filename with quotes and backslashes", () => {
    const data = new CrFormData();
    data.append("f", new CrBlob(["x"]), 'C:\\dir\\a "b".txt');
    expect(parsedFile(roundTrip(data), "f").name).toBe('C:\\dir\\a "b".txt');
  });

  test("a field name that looks like a filename parameter stays a string field", () => {
    const data = new CrFormData();
    data.append("a; filename=x", "v");
    expect([...roundTrip(data)]).toEqual([["a; filename=x", "v"]]);
  });

  test("binary file content that looks like delimiters, byte for byte", () => {
    const bytes = Uint8Array.from([...utf8Encode("\r\n--\r\n-x\r\n--bound"), 0, 0x80, 0xff, 0x0d, 0x0a, 0x2d, 0x2d]);
    const data = new CrFormData();
    data.append("f", new CrBlob([bytes]), "f.bin");
    data.append("after", "ok");
    const parsed = roundTrip(data, "boundary");
    expect(Array.from(blobBytes(parsedFile(parsed, "f")))).toEqual(Array.from(bytes));
    expect(parsed.get("after")).toBe("ok");
  });
});
