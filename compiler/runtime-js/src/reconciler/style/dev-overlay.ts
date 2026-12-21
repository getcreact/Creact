import {createElement, Fragment, type ReactNode, useState, useSyncExternalStore} from "react";

import {type CrDevWarning, devWarnings, isDevBuild, isTestRun, subscribeDevWarnings} from "./dev-warnings.js";

declare const __CREACT_DEV_OVERLAY__: boolean | undefined;

export function devOverlayEnabled(): boolean {
  if (!isDevBuild() || isTestRun()) return false;

  if ((globalThis as {__creactDevOverlay?: unknown}).__creactDevOverlay === false) return false;

  try {
    return __CREACT_DEV_OVERLAY__ !== false;
  } catch {
    return true;
  }
}

const BADGE_STYLE = {
  position: "absolute",
  right: 8,
  bottom: 8,
  zIndex: 2147483647,
  flexDirection: "column",
  alignItems: "flex-end",
  maxWidth: "90%",
  maxHeight: "60%",
} as const;

const BUTTON_STYLE = {
  flexDirection: "row",
  paddingTop: 4,
  paddingBottom: 4,
  paddingLeft: 10,
  paddingRight: 10,
  borderRadius: 12,
  backgroundColor: "#b45309",
  cursor: "pointer",
} as const;

const LIST_STYLE = {
  flexDirection: "column",
  marginBottom: 6,
  padding: 8,
  borderRadius: 6,
  backgroundColor: "rgba(17, 17, 17, 0.92)",
  overflowY: "auto",
  maxHeight: 360,
} as const;

const DISMISS_STYLE = {...BUTTON_STYLE, marginLeft: 4} as const;

const ROW_STYLE = {flexDirection: "row"} as const;

const TEXT_STYLE = {color: "#ffffff", fontSize: 12} as const;

const ITEM_STYLE = {color: "#fde68a", fontSize: 12, marginBottom: 4} as const;

function WarningList({items}: {items: readonly CrDevWarning[]}): ReactNode {
  return createElement(
    "box",
    {style: LIST_STYLE},
    items.map((w) => createElement("text", {key: w.key, style: ITEM_STYLE}, w.message)),
  );
}

function badgeButton(style: object, onClick: () => void, label: string): ReactNode {
  return createElement("box", {style, onClick}, createElement("text", {style: TEXT_STYLE}, label));
}

function CreactDevOverlay(): ReactNode {
  const items = useSyncExternalStore(subscribeDevWarnings, devWarnings, devWarnings);
  const [open, setOpen] = useState(false);
  const [dismissed, setDismissed] = useState(0);
  if (items.length <= dismissed) return null;

  const count = items.length - dismissed;
  const label = `${count} creact warning${count === 1 ? "" : "s"}`;
  const dismiss = () => {
    setOpen(false);
    setDismissed(items.length);
  };

  return createElement(
    "box",
    {style: BADGE_STYLE},
    open ? createElement(WarningList, {items: items.slice(dismissed)}) : null,
    createElement(
      "box",
      {style: ROW_STYLE},
      badgeButton(BUTTON_STYLE, () => setOpen(!open), open ? `${label} (hide)` : label),
      badgeButton(DISMISS_STYLE, dismiss, "×"),
    ),
  );
}

export function withDevOverlay(element: ReactNode): ReactNode {
  if (!devOverlayEnabled()) return element;

  return createElement(Fragment, null, element, createElement(CreactDevOverlay));
}
