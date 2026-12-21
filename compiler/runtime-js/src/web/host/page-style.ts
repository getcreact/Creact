import {type CrKeyframesTable, keyframesToCss} from "../css/keyframes.js";
import type {CrLayoutMode} from "../modules.js";
import type {CrDomDocument, CrDomElement} from "../types.js";
import {DEBUG_PANEL_CSS} from "./debug-panel-css.js";
import {createElement} from "./elements.js";
import {stageCss} from "./stage-css.js";
import type {CrWebFontFace} from "./types.js";

function fontFaceRule(font: CrWebFontFace): string {
  const weight = font.weight === undefined ? "400" : String(font.weight);

  return `@font-face { font-family: "${font.family}"; src: url("${font.url}"); font-weight: ${weight}; font-style: ${font.style ?? "normal"}; font-display: block; }`;
}

export default function createPageStyle(document: CrDomDocument, fonts: readonly CrWebFontFace[], keyframes: CrKeyframesTable, layoutMode: CrLayoutMode): CrDomElement {
  const style = createElement(document, "style");
  style.setAttribute("data-creact-web", "1");
  style.textContent = [DEBUG_PANEL_CSS + stageCss(layoutMode), fonts.map(fontFaceRule).join("\n"), keyframesToCss(keyframes)].join("\n");

  return style;
}
