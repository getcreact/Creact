import {afterEach, beforeEach} from "bun:test";
import type {ReactNode} from "react";

import {handleById} from "./registered-nodes.js";
import {resetStyleGlobals, setVars} from "./style-globals.js";
import {box, type CrStyleTablePage, currentProps, installStyleTablePage} from "./style-table-page.js";

export const ELEMENT_VARS_TABLE = {
  dark: {"--bg": "#000000"},
  alt: {"--bg": "#333333"},
  card: {backgroundColor: "var(--bg)"},
  theme: {"--c": "#ff0000"},
  text: {color: "var(--c, #00ff00)"},
  s4: {"--s": "4px"},
  pad: {padding: "var(--s) 8px"},
  grow: {flex: "var(--s)"},
  panel: {},
  ".dark .panel": {"--bg": "#222222", _target: "panel", _when: {up: [{classes: ["dark"]}]}},
  local: {"--w": "1px", _local: ["--w"]},
  wide: {borderWidth: "var(--w, 3px)"},
  thin: {"--t": "1px"},
  edged: {borderWidth: "var(--t, 3px)"},
  lvl: {"--d": "var(--bg)", paddingTop: "var(--d)"},
  ".zz.lvl": {width: 1, _target: "lvl", _when: {self: ["zz"]}},
  paint: {background: "var(--bg)", _important: ["background"]},
};

export function installElementVarsPage(): CrStyleTablePage {
  const page = installStyleTablePage(ELEMENT_VARS_TABLE);
  beforeEach(() => setVars({bg: "#ffffff"}));
  afterEach(resetStyleGlobals);

  return page;
}

export function propsOf(id: string): Record<string, unknown> {
  return currentProps(handleById(id));
}

export function card(): ReactNode {
  return box({id: "card", className: "card"});
}
