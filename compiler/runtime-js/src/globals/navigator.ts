import {platformValues} from "../reconciler/style/platform-values.js";
import {CrDOMException} from "./dom-exception.js";
import {platformLocale, platformShim} from "./platform-shim.js";
import {defineTag} from "./webidl/define.js";

const OS_TOKENS: Readonly<Record<string, string>> = {
  windows: "Windows NT 10.0; Win64; x64",
  macos: "Macintosh; Intel Mac OS X 10_15_7",
  linux: "X11; Linux x86_64",
  android: "Linux; Android 14",
  ios: "iPhone; CPU iPhone OS 17_0 like Mac OS X",
};

const PLATFORMS: Readonly<Record<string, string>> = {
  windows: "Win32",
  macos: "MacIntel",
  linux: "Linux x86_64",
  android: "Linux armv8l",
  ios: "iPhone",
};

function osName(): string {
  return platformLocale().platform ?? "unknown";
}

let languagesKey = "";

let languagesValue: readonly string[] = Object.freeze(["en-US"]);

function navigatorLanguages(): readonly string[] {
  const {languages, locale} = platformLocale();
  const list = languages?.length ? languages : locale ? [locale] : ["en-US"];
  const key = list.join(",");
  if (key !== languagesKey) {
    languagesKey = key;
    languagesValue = Object.freeze(list.slice());
  }

  return languagesValue;
}

function unsupported(method: string, alternative: string): Promise<never> {
  return Promise.reject(new CrDOMException(`navigator.clipboard.${method} is not supported: use ${alternative}`, "NotSupportedError"));
}

function noClipboard(): CrDOMException {
  return new CrDOMException("Clipboard is not available: the host installed no clipboard sink", "NotAllowedError");
}

class CrClipboard {
  writeText(text: string): Promise<void> {
    const shim = platformShim();
    try {
      if (!shim?.clipboardWriteText(String(text))) return Promise.reject(noClipboard());
    } catch (error) {
      return Promise.reject(error);
    }

    return Promise.resolve();
  }

  readText(): Promise<string> {
    const shim = platformShim();

    return new Promise<string>((resolve, reject) => {
      if (!shim?.clipboardReadText((text) => resolve(text ?? ""))) reject(noClipboard());
    });
  }

  write(_items: unknown): Promise<void> {
    return unsupported("write", "writeText");
  }

  read(): Promise<never> {
    return unsupported("read", "readText");
  }
}

defineTag(CrClipboard.prototype, "Clipboard");

export class CrNavigator {
  readonly clipboard: CrClipboard = new CrClipboard();

  get language(): string {
    return navigatorLanguages()[0] ?? "en-US";
  }

  get languages(): readonly string[] {
    return navigatorLanguages();
  }

  get onLine(): boolean {
    return true;
  }

  get userAgent(): string {
    const version = platformShim()?.version ?? "0.0.0";

    return `Mozilla/5.0 (${OS_TOKENS[osName()] ?? "Unknown"}) creact/${version}`;
  }

  get appVersion(): string {
    return this.userAgent.slice("Mozilla/".length);
  }

  get appName(): string {
    return "Netscape";
  }

  get appCodeName(): string {
    return "Mozilla";
  }

  get platform(): string {
    return PLATFORMS[osName()] ?? "";
  }

  get vendor(): string {
    return "";
  }

  get product(): string {
    return "Gecko";
  }

  get maxTouchPoints(): number {
    const values = platformValues();

    return values.pointer === "coarse" || values.anyPointer.includes("coarse") ? 5 : 0;
  }

  get hardwareConcurrency(): number {
    return platformShim()?.hardwareConcurrency() ?? 1;
  }

  get cookieEnabled(): boolean {
    return false;
  }

  get pdfViewerEnabled(): boolean {
    return false;
  }

  get webdriver(): boolean {
    return false;
  }
}

defineTag(CrNavigator.prototype, "Navigator");

export function installNavigator(globals: object): void {
  const target = globals as {navigator?: unknown};
  if (target.navigator === undefined || target.navigator === null) {
    target.navigator = new CrNavigator();
  }
}
