import {describe, expect, test} from "bun:test";
import {positionals} from "../cli/args.js";

describe("positionals", () => {
  test("drops flags and options", () => {
    expect(positionals(["check", "--strict", "-v", "build"])).toEqual(["check", "build"]);
  });

  test("drops the value that follows a value option", () => {
    const args = ["pin", "--repo", "owner/name", "sdl", "--markdown", "out.md", "main"];
    expect(positionals(args, ["repo", "markdown"])).toEqual(["pin", "sdl", "main"]);
  });

  test("keeps the word after a flag that takes no value", () => {
    expect(positionals(["--strict", "out"], ["formats"])).toEqual(["out"]);
  });
});
