import {describe, expect, test} from "bun:test";

import {utf8Encode} from "../src/globals/encoding/utf8.js";
import parseMultipart from "../src/globals/form-data/multipart-parse.js";

function part(name: string, value: string): string {
  return `--b\r\nContent-Disposition: form-data; name="${name}"\r\n\r\n${value}\r\n`;
}

const FAILURES: [string, string][] = [
  ["nothing here", "no opening boundary"],
  ["x", "no opening boundary"],
  ["--bx", "malformed boundary line"],
  ["--b", "malformed boundary line"],
  ['--b\r\nContent-Disposition: form-data; name="a"', "unterminated part headers"],
  ['--b\r\nContent-Disposition: form-data; name="a"\r\n\r\nval', "no closing boundary"],
  [`${part("a", "1")}--b\r\nContent-Disposition: form-data`, "unterminated part headers"],
  [`--b\r\nContent-Disposition: form-data; name="lost"\r\n${part("a", "1")}--b--`, "unterminated part headers"],
  ["--b\r\n\r\nno headers\r\n--b--", "part without a form-data name"],
  ['--b\r\nContent-Disposition: attachment; name="a"\r\n\r\n1\r\n--b--', "part without a form-data name"],
  ['--b\r\nContent-Disposition: form-data-x; name="a"\r\n\r\n1\r\n--b--', "part without a form-data name"],
  ["--b\r\nContent-Disposition: form-data\r\n\r\n1\r\n--b--", "part without a form-data name"],
  ["--b\r\nContent-Type: text/plain\r\n\r\n1\r\n--b--", "part without a form-data name"],
];

describe("parseMultipart errors", () => {
  test.each(FAILURES)("%p fails with %p", (body, why) => {
    expect(() => parseMultipart(utf8Encode(body), "multipart/form-data; boundary=b")).toThrow(new TypeError(`Failed to parse body as FormData: ${why}`));
  });

  test.each(["multipart/form-data", "multipart/form-data; charset=utf-8", ""])("the content type %p without a boundary fails", (contentType) => {
    expect(() => parseMultipart(utf8Encode("--b--"), contentType)).toThrow(new TypeError("Failed to parse body as FormData: no boundary in the content type"));
  });
});
