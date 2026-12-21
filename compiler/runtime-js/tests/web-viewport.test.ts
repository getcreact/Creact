import {afterEach, describe, expect, test} from "bun:test";

import {CrScreen, installViewport} from "../src/globals/viewport.js";
import {installFakePlatform, setFakeViewport, uninstallFakePlatform} from "./support/fake-platform.js";

afterEach(() => {
  uninstallFakePlatform();
});

function installedViewport(): Record<string, unknown> {
  installFakePlatform({viewport: {width: 800, height: 600, deviceScale: 2}});
  const g: Record<string, unknown> = {};
  installViewport(g);

  return g;
}

function screenOf(g: Record<string, unknown>): CrScreen {
  const screen = g.screen;
  if (!(screen instanceof CrScreen)) throw new TypeError("installViewport did not define a CrScreen");

  return screen;
}

describe("installViewport", () => {
  test("defines the window size and pixel ratio from the platform viewport", () => {
    const g = installedViewport();

    expect([g.innerWidth, g.innerHeight, g.outerWidth, g.outerHeight, g.devicePixelRatio]).toEqual([800, 600, 800, 600, 2]);
  });

  test("defines the window position and scroll offsets as zero", () => {
    const g = installedViewport();

    expect([g.screenX, g.screenY, g.screenLeft, g.screenTop, g.scrollX, g.scrollY, g.pageXOffset, g.pageYOffset]).toEqual([0, 0, 0, 0, 0, 0, 0, 0]);
  });

  test("the window size follows viewport changes", () => {
    const g = installedViewport();

    setFakeViewport({width: 400, height: 900, deviceScale: 3});

    expect([g.innerWidth, g.innerHeight, g.devicePixelRatio]).toEqual([400, 900, 3]);
  });

  test("keeps what the global already has", () => {
    const g: Record<string, unknown> = {innerWidth: 5, scrollY: 12};

    installViewport(g);

    expect(g.innerWidth).toBe(5);
    expect(g.scrollY).toBe(12);
  });
});

describe("screen", () => {
  test("reports the viewport size and a 24-bit depth", () => {
    const screen = screenOf(installedViewport());

    expect([screen.width, screen.height, screen.availWidth, screen.availHeight]).toEqual([800, 600, 800, 600]);
    expect([screen.colorDepth, screen.pixelDepth]).toEqual([24, 24]);
  });

  test("a wide viewport is landscape-primary at angle 0", () => {
    const screen = screenOf(installedViewport());

    expect(screen.orientation.type).toBe("landscape-primary");
    expect(screen.orientation.angle).toBe(0);
  });

  test("the orientation follows viewport changes", () => {
    const screen = screenOf(installedViewport());

    setFakeViewport({width: 400, height: 900, deviceScale: 3});

    expect(screen.orientation.type).toBe("portrait-primary");
  });
});
