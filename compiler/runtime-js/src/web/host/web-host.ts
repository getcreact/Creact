import type {CrDomDocument, CrDomElement, CrDomEventLike, CrDomWindow} from "../types.js";
import {ColorSchemeWatcher} from "./color-scheme.js";
import {DebugPanelControls, scaleText} from "./debug-panel-controls.js";
import createDrivers from "./drivers.js";
import {addClass, hasClass, removeClass} from "./elements.js";
import {publishHost, publishViewport, releaseHost} from "./globals.js";
import {LogPanel} from "./log-panel.js";
import createPageStyle from "./page-style.js";
import {readPreference, savePreference} from "./preferences.js";
import {viewportSize} from "./settings.js";
import {StageView} from "./stage-view.js";
import type {CrHostDrivers, CrHostSettings, CrScaleMode, CrStyleTables, CrWebHost, CrWebHostOptions} from "./types.js";

const PAGE_CLASS = "cr-page";

const DEBUG_PANEL_ATTRIBUTE = "data-cr-debug-panel";

function hideKeyFromApp(event: CrDomEventLike): void {
  event.preventDefault();
  event.stopPropagation();
  event.stopImmediatePropagation?.();
}

export class WebHost implements CrWebHost {
  readonly stage: CrDomElement;

  private readonly view: StageView;

  private readonly controls: DebugPanelControls;

  private readonly logPanel: LogPanel;

  private readonly pageStyle: CrDomElement;

  private readonly drivers: CrHostDrivers;

  private readonly colorScheme: ColorSchemeWatcher;

  private debugPanelVisible: boolean;

  private scaleMode: CrScaleMode;

  private mountClassAdded = false;

  constructor(
    private readonly document: CrDomDocument,
    private readonly window: CrDomWindow,
    private readonly mount: CrDomElement,
    private readonly settings: CrHostSettings,
    options: CrWebHostOptions,
    tables: CrStyleTables,
  ) {
    this.debugPanelVisible = readPreference(window, settings.debugPanelPref) ?? options.showDebugPanel === true;
    this.scaleMode = readPreference(window, settings.scalePref) ?? 1;
    this.pageStyle = createPageStyle(document, options.fonts ?? [], tables.keyframes, settings.layoutMode);
    this.view = new StageView(document, window, {
      width: settings.width,
      height: settings.height,
      clearColor: settings.clearColor,
      fontFamily: options.defaultFontFamily,
    });
    this.stage = this.view.stage;
    this.logPanel = new LogPanel(document);
    this.controls = this.createControls(options);
    this.drivers = createDrivers({
      document,
      window,
      stage: this.stage,
      assetsBase: options.assetsBase ?? "/",
      layoutMode: settings.layoutMode,
      getScale: () => this.view.scale,
      log: this.log,
    });
    this.colorScheme = new ColorSchemeWatcher(window, () => this.publishViewport());

    this.attach();
  }

  pushEvent(event: unknown): void {
    this.drivers.native.pushEvent(event);
  }

  log = (line: string): void => {
    this.logPanel.append(line);
  };

  setScale(scale: CrScaleMode): void {
    this.setScaleMode(scale, true);
  }

  getScale(): CrScaleMode {
    return this.scaleMode;
  }

  setDebugPanel(visible: boolean): void {
    if (this.debugPanelVisible === visible) return;

    this.debugPanelVisible = visible;
    this.applyDebugPanel();
    savePreference(this.window, this.settings.debugPanelPref, visible ? "1" : "0");
    this.log(`[host] debug panel ${visible ? "shown" : "hidden"} (${this.settings.toggleKey} toggles)`);
  }

  toggleDebugPanel(): boolean {
    this.setDebugPanel(!this.debugPanelVisible);

    return this.debugPanelVisible;
  }

  isDebugPanelVisible(): boolean {
    return this.debugPanelVisible;
  }

  dispose(): void {
    this.window.removeEventListener("resize", this.onResize);
    this.window.removeEventListener("keydown", this.onDebugPanelToggleKey, true);
    this.window.removeEventListener("keyup", this.onDebugPanelToggleKey, true);
    this.colorScheme.dispose();
    this.drivers.input.dispose();

    this.pageStyle.remove();
    for (const element of this.debugPanelElements()) element.remove();
    if (this.mountClassAdded) removeClass(this.mount, PAGE_CLASS);

    this.mount.removeAttribute(DEBUG_PANEL_ATTRIBUTE);
    this.document.documentElement?.removeAttribute(DEBUG_PANEL_ATTRIBUTE);
    releaseHost(this, this.drivers);
  }

  private createControls(options: CrWebHostOptions): DebugPanelControls {
    return new DebugPanelControls(this.document, {
      title: options.title ?? "creact web host",
      toggleKey: this.settings.toggleKey,
      screens: options.screens ?? [],
      onScreen: (screen) => {
        const event = {type: options.screenEventType, screen: screen.id};
        this.pushEvent(event);
        this.log(`[host] pushEvent ${JSON.stringify(event)}`);
      },
      onScale: (mode) => this.setScaleMode(mode, true),
      onHide: () => this.setDebugPanel(false),
      onReveal: () => this.setDebugPanel(true),
      onClearLog: () => this.logPanel.clear(),
    });
  }

  private debugPanelElements(): CrDomElement[] {
    return [this.view.wrap, this.controls.bar, this.logPanel.element, this.controls.reveal];
  }

  private attach(): void {
    this.document.head.appendChild(this.pageStyle);
    this.mountClassAdded = !hasClass(this.mount, PAGE_CLASS);
    if (this.mountClassAdded) addClass(this.mount, PAGE_CLASS);

    for (const element of this.debugPanelElements()) this.mount.appendChild(element);

    publishHost(this, this.drivers);

    this.window.addEventListener("keydown", this.onDebugPanelToggleKey, true);
    this.window.addEventListener("keyup", this.onDebugPanelToggleKey, true);
    this.window.addEventListener("resize", this.onResize);

    this.applyDebugPanel();
    this.setScaleMode(this.scaleMode, false);
  }

  private setScaleMode(mode: CrScaleMode, persist: boolean): void {
    this.scaleMode = mode;
    this.view.applyScale(mode);
    this.controls.showScale(mode);
    if (persist) savePreference(this.window, this.settings.scalePref, scaleText(mode));
  }

  private applyDebugPanel(): void {
    const flag = this.debugPanelVisible ? "1" : "0";
    this.mount.setAttribute(DEBUG_PANEL_ATTRIBUTE, flag);
    this.document.documentElement?.setAttribute(DEBUG_PANEL_ATTRIBUTE, flag);
    this.controls.showDebugPanelVisible(this.debugPanelVisible);
  }

  private onDebugPanelToggleKey = (event: CrDomEventLike): void => {
    if (event.key !== this.settings.toggleKey) return;

    hideKeyFromApp(event);
    if (event.type === "keydown" && !event.repeat) this.toggleDebugPanel();
  };

  private onResize = (): void => {
    if (this.settings.fillViewport) this.fitStageToWindow();

    this.view.applyScale(this.scaleMode);
  };

  private fitStageToWindow(): void {
    const size = viewportSize(this.window);
    if (this.view.resize(size.width, size.height)) this.publishViewport();
  }

  private publishViewport(): void {
    publishViewport({
      width: this.view.width,
      height: this.view.height,
      colorScheme: this.colorScheme.scheme,
    });
  }
}
