import type {CrDomDocument, CrDomElement, CrDomWindow} from "../types.js";
import {createElement} from "./elements.js";
import type {CrScaleMode} from "./types.js";

const FIT_MARGIN = 16;

interface CrStageViewOptions {
  readonly width: number;
  readonly height: number;
  readonly clearColor: string;
  readonly fontFamily?: string;
}

export class StageView {
  readonly wrap: CrDomElement;

  readonly stage: CrDomElement;

  width: number;

  height: number;

  scale = 1;

  private readonly box: CrDomElement;

  constructor(
    document: CrDomDocument,
    private readonly window: CrDomWindow,
    options: CrStageViewOptions,
  ) {
    this.wrap = createElement(document, "div", "cr-stage-wrap");
    this.box = createElement(document, "div", "cr-stage-box");
    this.stage = createElement(document, "div", "cr-stage");
    this.width = options.width;
    this.height = options.height;

    this.stage.setAttribute("id", "cr-stage");
    this.stage.style.setProperty("background-color", options.clearColor);
    if (options.fontFamily) this.stage.style.setProperty("font-family", options.fontFamily);

    this.writeStageSize();

    this.box.appendChild(this.stage);
    this.wrap.appendChild(this.box);
  }

  resize(width: number, height: number): boolean {
    if (width === this.width && height === this.height) return false;

    this.width = width;
    this.height = height;
    this.writeStageSize();

    return true;
  }

  applyScale(mode: CrScaleMode): void {
    this.scale = mode === "fit" ? this.fitScale() : mode;

    const boxWidth = Math.round(this.width * this.scale);
    const boxHeight = Math.round(this.height * this.scale);
    const left = Math.max(0, Math.round((this.window.innerWidth - boxWidth) / 2));
    const top = Math.max(0, Math.round((this.window.innerHeight - boxHeight) / 2));

    this.stage.style.setProperty("transform", `scale(${this.scale})`);
    this.box.style.setProperty("width", `${boxWidth}px`);
    this.box.style.setProperty("height", `${boxHeight}px`);
    this.box.style.setProperty("left", `${left}px`);
    this.box.style.setProperty("top", `${top}px`);
  }

  private fitScale(): number {
    const scale = Math.min((this.window.innerWidth - FIT_MARGIN) / this.width, (this.window.innerHeight - FIT_MARGIN) / this.height);

    return Number.isFinite(scale) && scale > 0 ? scale : 1;
  }

  private writeStageSize(): void {
    this.stage.style.setProperty("width", `${this.width}px`);
    this.stage.style.setProperty("height", `${this.height}px`);
  }
}
