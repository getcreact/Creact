export const DEBUG_PANEL_CSS = `
html[data-cr-debug-panel="0"] { background: #000000; }
.cr-page {
  margin: 0;
  padding: 0;
  min-height: 100%;
  background: #05070c;
  color: #cbd5e1;
  font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
  font-size: 12px;
  box-sizing: border-box;
}
.cr-page[data-cr-debug-panel="0"] { background: #000000; }
.cr-page[data-cr-debug-panel="0"] .cr-debug-panel { display: none !important; }
.cr-page[data-cr-debug-panel="1"] .cr-reveal { display: none !important; }
.cr-controls {
  position: fixed;
  top: 8px;
  left: 8px;
  right: 8px;
  z-index: 2147483000;
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  gap: 6px;
  padding: 6px 8px;
  background: rgba(13, 18, 32, 0.94);
  border: 1px solid #1e293b;
  border-radius: 6px;
  box-sizing: border-box;
}
.cr-controls button, .cr-controls select {
  font: inherit;
  color: #e2e8f0;
  background: #1e293b;
  border: 1px solid #334155;
  border-radius: 4px;
  padding: 3px 9px;
  cursor: pointer;
}
.cr-controls button:hover { background: #334155; }
.cr-controls button[data-on="1"] { background: #3b82f6; border-color: #60a5fa; }
.cr-controls .cr-sep { flex: 1 1 auto; }
.cr-controls label { opacity: 0.7; }
.cr-stage-wrap {
  position: fixed;
  left: 0;
  top: 0;
  right: 0;
  bottom: 0;
  overflow: auto;
  z-index: 0;
}
.cr-stage-box {
  position: absolute;
  left: 0;
  top: 0;
}
.cr-log {
  position: fixed;
  left: 8px;
  right: 8px;
  bottom: 8px;
  z-index: 2147483000;
  height: 150px;
  overflow: auto;
  background: rgba(13, 18, 32, 0.94);
  border: 1px solid #1e293b;
  border-radius: 6px;
  padding: 6px 8px;
  white-space: pre-wrap;
  line-height: 1.45;
  box-sizing: border-box;
}
.cr-log-line { color: #94a3b8; }
.cr-reveal {
  position: fixed;
  top: 0;
  right: 0;
  z-index: 2147483001;
  width: 22px;
  height: 22px;
  margin: 0;
  padding: 0;
  border: 0;
  border-bottom-left-radius: 6px;
  background: rgba(59, 130, 246, 0);
  color: rgba(226, 232, 240, 0);
  font: inherit;
  line-height: 22px;
  text-align: center;
  cursor: pointer;
  opacity: 0;
  transition: opacity 120ms linear;
}
.cr-reveal:hover, .cr-reveal:focus {
  opacity: 1;
  background: rgba(59, 130, 246, 0.95);
  color: #e2e8f0;
  outline: none;
}
`;
