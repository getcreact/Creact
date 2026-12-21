import {fakeNetwork} from "./fake-network.js";
import type {FakePlatform, FakePlatformOptions} from "./fake-platform-types.js";

type FakeRecords = Pick<FakePlatform, "saved" | "opened" | "clipboardText" | "httpCalls" | "sockets" | "autoRespond" | "failNextConnect">;

interface SavedGlobals {
  platform: unknown;
  viewport: unknown;
}

let saved: SavedGlobals | null = null;

const g = globalThis as {
  __cr_platform?: unknown;
  __cr_viewport?: unknown;
  __cr_invalidateViewport?: () => void;
};

function later(fn: () => void): void {
  setTimeout(fn, 0);
}

export function flush(times = 2): Promise<void> {
  let p = Promise.resolve();
  for (let i = 0; i < times; i++) p = p.then(() => new Promise<void>((r) => setTimeout(r, 0)));

  return p;
}

function createFakePlatform(options: FakePlatformOptions = {}): FakePlatform {
  let storage = options.storage ?? null;
  const fake: FakeRecords = {
    saved: [],
    opened: [],
    clipboardText: null,
    httpCalls: [],
    sockets: [],
    autoRespond: null,
    failNextConnect: false,
  };

  return Object.assign(fake, fakeNetwork(fake, options), {
    version: "0.1.0",
    getRandomValues(view: Uint8Array): void {
      crypto.getRandomValues(view);
    },
    storageLoad: () => storage,
    storageSave(json: string): void {
      storage = json;
      fake.saved.push(json);
    },
    storagePersistent: () => options.persistent ?? true,
    openUrl(url: string): boolean {
      if (options.openUrl === false) return false;

      fake.opened.push(url);

      return true;
    },
    clipboardWriteText(text: string): boolean {
      if (options.clipboard === false) return false;

      fake.clipboardText = text;

      return true;
    },
    clipboardReadText(done: (text: string | null) => void): boolean {
      if (options.clipboard === false) return false;

      const text = fake.clipboardText;
      later(() => done(text));

      return true;
    },
    hardwareConcurrency: () => 8,
  });
}

export function installFakePlatform(options: FakePlatformOptions = {}): FakePlatform {
  saved ??= {platform: g.__cr_platform, viewport: g.__cr_viewport};
  const fake = createFakePlatform(options);
  g.__cr_platform = fake;
  g.__cr_viewport = {
    width: 1024,
    height: 768,
    ...options.viewport,
    conventions: options.conventions ?? {},
  };

  return fake;
}

export function setFakeViewport(viewport: Record<string, unknown>): void {
  const conventions = (g.__cr_viewport as {conventions?: unknown} | undefined)?.conventions ?? {};
  g.__cr_viewport = {conventions, ...viewport};
  g.__cr_invalidateViewport?.();
}

export function uninstallFakePlatform(): void {
  if (!saved) return;

  if (saved.platform === undefined) delete g.__cr_platform;
  else g.__cr_platform = saved.platform;

  if (saved.viewport === undefined) delete g.__cr_viewport;
  else g.__cr_viewport = saved.viewport;

  saved = null;
}
