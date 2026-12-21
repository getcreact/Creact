import type {CrDomDocument, CrDomElement} from "../types.js";
import {createButton, createElement} from "./elements.js";
import type {CrScaleMode, CrWebScreenOption} from "./types.js";

interface CrDebugPanelControlsOptions {
  readonly title: string;
  readonly toggleKey: string;
  readonly screens: readonly CrWebScreenOption[];

  onScreen(screen: CrWebScreenOption): void;

  onScale(mode: CrScaleMode): void;

  onHide(): void;

  onReveal(): void;

  onClearLog(): void;
}

const SCALE_CHOICES: ReadonlyArray<{readonly value: string; readonly label: string}> = [
  {value: "2", label: "2x"},
  {value: "1", label: "1x"},
  {value: "0.75", label: "0.75x"},
  {value: "0.5", label: "0.5x"},
  {value: "fit", label: "fit"},
];

export function scaleText(mode: CrScaleMode): string {
  return mode === "fit" ? "fit" : String(mode);
}

function parseScaleChoice(value: string): CrScaleMode {
  return value === "fit" ? "fit" : Number(value);
}

export class DebugPanelControls {
  readonly bar: CrDomElement;

  readonly reveal: CrDomElement;

  private readonly select: CrDomElement;

  private readonly hideButton: CrDomElement;

  constructor(
    private readonly document: CrDomDocument,
    options: CrDebugPanelControlsOptions,
  ) {
    this.bar = createElement(document, "div", "cr-controls cr-debug-panel");
    this.select = this.scaleSelect(options.onScale);
    this.hideButton = createButton(document, `hide debug panel (${options.toggleKey})`, options.onHide);
    this.hideButton.setAttribute("id", "cr-hide-debug-panel");
    this.reveal = this.revealButton(options.toggleKey, options.onReveal);

    this.bar.appendChild(this.titleLabel(options.title));
    this.appendScreenButtons(options.screens, options.onScreen);
    this.bar.appendChild(createElement(document, "span", "cr-sep"));
    this.bar.appendChild(this.textLabel("label", "scale"));
    this.bar.appendChild(this.select);
    this.bar.appendChild(this.oneToOneButton(options.onScale));
    this.bar.appendChild(this.hideButton);
    this.bar.appendChild(createButton(document, "clear log", options.onClearLog));
  }

  showScale(mode: CrScaleMode): void {
    this.select.value = scaleText(mode);
  }

  showDebugPanelVisible(visible: boolean): void {
    this.hideButton.setAttribute("data-on", visible ? "0" : "1");
  }

  private textLabel(tag: string, text: string): CrDomElement {
    const label = createElement(this.document, tag);
    label.textContent = text;

    return label;
  }

  private titleLabel(title: string): CrDomElement {
    const label = this.textLabel("span", title);
    label.style.setProperty("color", "#e2e8f0");
    label.style.setProperty("font-weight", "600");

    return label;
  }

  private appendScreenButtons(screens: readonly CrWebScreenOption[], onScreen: (screen: CrWebScreenOption) => void): void {
    const buttons = screens.map((screen) => {
      const button = createButton(this.document, screen.label, () => {
        for (const other of buttons) other.setAttribute("data-on", other === button ? "1" : "0");
        onScreen(screen);
      });
      button.setAttribute("data-screen", String(screen.id));
      this.bar.appendChild(button);

      return button;
    });

    buttons[0]?.setAttribute("data-on", "1");
  }

  private scaleSelect(onScale: (mode: CrScaleMode) => void): CrDomElement {
    const select = createElement(this.document, "select");
    select.setAttribute("id", "cr-scale");
    select.innerHTML = SCALE_CHOICES.map((choice) => `<option value="${choice.value}">${choice.label}</option>`).join("");
    select.addEventListener("change", () => onScale(parseScaleChoice(select.value)));

    return select;
  }

  private oneToOneButton(onScale: (mode: CrScaleMode) => void): CrDomElement {
    const button = createButton(this.document, "1:1", () => onScale(1));
    button.setAttribute("id", "cr-scale-1x");
    button.setAttribute("title", "snap to exactly 1x for pixel comparison");

    return button;
  }

  private revealButton(toggleKey: string, onReveal: () => void): CrDomElement {
    const button = createButton(this.document, "≡", onReveal);
    button.className = "cr-reveal";
    button.setAttribute("type", "button");
    button.setAttribute("title", `show debug panel (${toggleKey})`);
    button.setAttribute("aria-label", "show debug panel");

    return button;
  }
}
