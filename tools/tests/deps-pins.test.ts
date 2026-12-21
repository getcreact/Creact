import {describe, expect, test} from "bun:test";
import {isNewer, newestTag, parseLsRemote, readPins, resolveRef} from "../deps/pins.js";

const LS_REMOTE = [
  "aaa\trefs/heads/main",
  "bbb\trefs/tags/release-3.4.8",
  "ccc\trefs/tags/release-3.4.10",
  "ddd\trefs/tags/release-3.4.10^{}",
  "eee\trefs/tags/release-2.32.50",
  "fff\trefs/tags/prerelease-3.5.0",
  "ggg\trefs/tags/release-3.5.0-rc1",
  "hhh\trefs/tags/release-2017.02.07.00",
].join("\n");

describe("dependency pins", () => {
  test("an annotated tag resolves to the commit it points at", () => {
    expect(resolveRef(parseLsRemote(LS_REMOTE), "release-3.4.10")).toBe("ddd");
  });

  test("a lightweight tag resolves to its own commit", () => {
    expect(resolveRef(parseLsRemote(LS_REMOTE), "release-3.4.8")).toBe("bbb");
  });

  test("a branch resolves to its head", () => {
    expect(resolveRef(parseLsRemote(LS_REMOTE), "main")).toBe("aaa");
  });

  test("an unknown ref resolves to nothing", () => {
    expect(resolveRef(parseLsRemote(LS_REMOTE), "missing")).toBeUndefined();
  });

  test("the newest tag compares numerically within the tracked line", () => {
    expect(newestTag(parseLsRemote(LS_REMOTE), "release-3.", "release-3.4.8")).toBe("release-3.4.10");
  });

  test("the newest tag keeps the pinned tag's number of parts", () => {
    expect(newestTag(parseLsRemote(LS_REMOTE), "release-", "release-3.4.8")).toBe("release-3.4.10");
  });

  test("a tag with higher numbers is newer", () => {
    expect(isNewer("release-3.4.10", "release-3.4.8", "release-3.")).toBe(true);
  });

  test("the same tag is not newer", () => {
    expect(isNewer("release-3.4.8", "release-3.4.8", "release-3.")).toBe(false);
  });

  test("tags compare by number, not by text", () => {
    expect(isNewer("v0.9.0", "v0.15.1", "v")).toBe(false);
  });

  test("every pin names a repo, a full commit and a sha256", () => {
    for (const pin of Object.values(readPins())) {
      expect(pin.repo).toMatch(/^[\w.-]+\/[\w.-]+$/);
      expect(pin.commit).toMatch(/^[0-9a-f]{40}$/);
      expect(pin.sha256).toMatch(/^[0-9a-f]{64}$/);
      expect(Boolean(pin.tag) !== Boolean(pin.branch)).toBe(true);
    }
  });
});
