import {describe, expect, test} from "bun:test";

import {blobBytes} from "../src/globals/blob.js";
import {CrFile} from "../src/globals/blob/file.js";
import {utf8Encode} from "../src/globals/encoding/utf8.js";
import type {CrFormData} from "../src/globals/form-data.js";
import parseMultipart from "../src/globals/form-data/multipart-parse.js";

function parse(body: string): CrFormData {
  return parseMultipart(utf8Encode(body), "multipart/form-data; boundary=b");
}

function part(name: string, value: string): string {
  return `--b\r\nContent-Disposition: form-data; name="${name}"\r\n\r\n${value}\r\n`;
}

function fileUnder(data: CrFormData, name: string): CrFile {
  const value = data.get(name);
  if (!(value instanceof CrFile)) throw new Error(`expected a File under ${name}`);

  return value;
}

describe("parseMultipart boundaries", () => {
  test("reads a quoted boundary from the content type", () => {
    const body = utf8Encode('--x y\r\nContent-Disposition: form-data; name="a"\r\n\r\n1\r\n--x y--');
    expect([...parseMultipart(body, 'multipart/form-data; charset=utf-8; Boundary="x y"')]).toEqual([["a", "1"]]);
  });

  test("ignores text before the first boundary and after the last", () => {
    expect([...parse(`preamble\r\n${part("a", "1")}--b--\r\nepilogue`)]).toEqual([["a", "1"]]);
  });

  test("accepts a closing boundary without a line break", () => {
    expect([...parse(`${part("a", "1")}${part("b", "")}--b--`)]).toEqual([
      ["a", "1"],
      ["b", ""],
    ]);
  });

  test.each(["\r\n-x", "\r\r\n"])("keeps the false start %p before the delimiter in the value", (value) => {
    expect(parse(`${part("a", value)}--b--`).get("a")).toBe(value);
  });
});

describe("parseMultipart headers", () => {
  const file = fileUnder(parse("--b\r\nX-Junk\r\ncontent-disposition: form-data; name=a; filename=a.txt\r\nCONTENT-TYPE: text/csv\r\n\r\n1,2\r\n--b--"), "a");

  test("reads header names in any case", () => {
    expect([file.name, file.type]).toEqual(["a.txt", "text/csv"]);
  });

  test("skips header lines without a colon", () => {
    expect(Array.from(blobBytes(file))).toEqual([0x31, 0x2c, 0x32]);
  });

  test("does not look for parameters inside a quoted value", () => {
    expect([...parse('--b\r\nContent-Disposition: form-data; name="a; filename=\\"x\\""\r\n\r\nv\r\n--b--')]).toEqual([['a; filename="x"', "v"]]);
  });
});

describe("parseMultipart files", () => {
  const empty = fileUnder(parse('--b\r\nContent-Disposition: form-data; name="f"; filename="e.txt"\r\n\r\n\r\n--b--'), "f");

  test("a file part without a Content-Type is text/plain", () => {
    expect(empty.type).toBe("text/plain");
  });

  test("an empty file part gives an empty file", () => {
    expect(empty.size).toBe(0);
  });

  test("file contents are copied out of the body", () => {
    const body = utf8Encode('--b\r\nContent-Disposition: form-data; name="f"; filename="f"\r\n\r\nabc\r\n--b--');
    const file = fileUnder(parseMultipart(body, "multipart/form-data; boundary=b"), "f");
    body.fill(0);
    expect(Array.from(blobBytes(file))).toEqual([0x61, 0x62, 0x63]);
  });
});

describe("parseMultipart reads bun's own multipart encoding", () => {
  async function parsedNativeForm(): Promise<CrFormData> {
    const native = new FormData();
    native.append("x", "1");
    native.append("y", new Blob(["data"], {type: "text/csv"}), "y.csv");
    const response = new Response(native);
    const contentType = response.headers.get("content-type") ?? "";

    return parseMultipart(new Uint8Array(await response.arrayBuffer()), contentType);
  }

  test("string fields", async () => {
    expect((await parsedNativeForm()).get("x")).toBe("1");
  });

  test("file fields with their name and content", async () => {
    const file = fileUnder(await parsedNativeForm(), "y");
    expect(file.name).toBe("y.csv");
    expect(await file.text()).toBe("data");
  });
});
