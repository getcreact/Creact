import type {CrLayoutMode} from "../modules.js";

export const STAGE_CSS = `
.cr-stage {
  position: relative;
  overflow: hidden;
  transform-origin: 0 0;
  font-family: "DejaVu Sans", Arial, "Segoe UI", sans-serif;
  font-size: 16px;
  font-weight: 400;
  font-style: normal;
  line-height: normal;
  letter-spacing: normal;
  white-space: normal;
  text-align: left;
  text-transform: none;
  color: #ffffff;
}
.cr-node {
  max-width: none;
  max-height: none;
  margin: 0;
  padding: 0;
  border: 0 solid transparent;
  border-radius: 0;
  background-color: transparent;
  background-repeat: no-repeat;
  box-shadow: none;
  overflow: visible;
  font: inherit;
  color: inherit;
  letter-spacing: inherit;
  text-align: inherit;
  text-transform: inherit;
  white-space: inherit;
  text-decoration: none;
  outline: none;
  appearance: none;
  -webkit-appearance: none;
  scrollbar-width: none;
  -ms-overflow-style: none;
}
.cr-node::-webkit-scrollbar { width: 0; height: 0; display: none; }
`;

export const NATIVE_LAYOUT_CSS = `
.cr-stage, .cr-stage *, .cr-stage *::before, .cr-stage *::after {
  box-sizing: border-box;
}
.cr-stage {
  white-space: pre-wrap;
}
.cr-node {
  display: flex;
  flex-direction: column;
  flex-wrap: nowrap;
  align-items: stretch;
  align-content: flex-start;
  justify-content: flex-start;
  align-self: auto;
  flex-grow: 0;
  flex-shrink: 0;
  flex-basis: auto;
  position: relative;
  min-width: 0;
  min-height: 0;
}
.cr-image { display: block; }
`;

export const ELEMENT_CSS = `
.cr-text { display: block; overflow-wrap: normal; }
.cr-node.cr-span { display: inline; }
.cr-textinput { display: block; cursor: text; }
.cr-node[role="button"] { cursor: pointer; }
.cr-node[role="button"][disabled] { cursor: default; }
.cr-image { object-fit: fill; }
.cr-svg > svg { display: block; width: 100%; height: 100%; }
.cr-node::placeholder { color: var(--cr-placeholder-color, #808080); opacity: 1; }
.cr-textinput::selection { background-color: var(--cr-selection-color, rgba(51, 144, 255, 0.4)); }
textarea.cr-textinput { resize: none; }
`;

export function stageCss(layoutMode: CrLayoutMode): string {
  const layout = layoutMode === "native" ? NATIVE_LAYOUT_CSS : "";

  return STAGE_CSS + layout + ELEMENT_CSS;
}
