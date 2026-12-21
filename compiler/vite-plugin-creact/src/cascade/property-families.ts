import {CORNER_RADIUS_KEYS} from "../emit/border.js";
import {RECT_SIDES} from "../emit/box-model.js";
import {kebabToCamel} from "../emit/prop-tables.js";

function sided(prefix: string, suffix = ""): string[] {
  return RECT_SIDES.map((side) => `${prefix}${side}${suffix}`);
}

function boxFamily(name: "padding" | "margin"): string[] {
  return [...sided(name), `${name}X`, `${name}Y`];
}

const BORDER_WIDTHS = ["borderWidth", ...sided("border", "Width")];

const BORDER_COLORS = ["borderColor", ...sided("border", "Color")];

const BORDER_STYLES = ["borderStyle", ...sided("border", "Style")];

const FAMILIES: Readonly<Record<string, readonly string[]>> = {
  padding: boxFamily("padding"),
  margin: boxFamily("margin"),
  inset: ["inset", "top", "right", "bottom", "left"],
  "border-radius": ["borderRadius", ...CORNER_RADIUS_KEYS],
  gap: ["gap", "rowGap", "columnGap"],
  "border-width": BORDER_WIDTHS,
  "border-color": BORDER_COLORS,
  "border-style": BORDER_STYLES,
  border: [...BORDER_WIDTHS, ...BORDER_COLORS, ...BORDER_STYLES],
  "border-top": ["borderTopWidth", "borderTopColor", "borderTopStyle"],
  "border-right": ["borderRightWidth", "borderRightColor", "borderRightStyle"],
  "border-bottom": ["borderBottomWidth", "borderBottomColor", "borderBottomStyle"],
  "border-left": ["borderLeftWidth", "borderLeftColor", "borderLeftStyle"],
  flex: ["flex", "flexGrow", "flexShrink", "flexBasis"],
  "flex-flow": ["flexDirection", "flexWrap"],
  overflow: ["overflow", "overflowX", "overflowY"],
  outline: ["outline", "outlineStyle", "outlineWidth", "outlineColor"],
  font: ["fontFamily", "fontSize", "fontWeight", "fontStyle", "lineHeight"],
  "text-decoration": ["textDecoration", "textDecorationLine", "textDecorationColor", "textDecorationStyle", "textDecorationThickness"],
  "overscroll-behavior": ["overscrollBehavior", "overscrollBehaviorX", "overscrollBehaviorY"],
  "line-clamp": ["lineClamp"],
  "-webkit-line-clamp": ["lineClamp"],
  background: ["backgroundColor", "backgroundImage"],
  "place-content": ["alignContent", "justifyContent"],
  "place-items": ["alignItems", "justifyItems"],
  "place-self": ["alignSelf", "justifySelf"],
  "text-wrap": ["whiteSpace"],
  "text-wrap-mode": ["whiteSpace"],
  "white-space-collapse": ["whiteSpace"],
};

export function resetKeys(property: string): readonly string[] {
  return FAMILIES[property] ?? [kebabToCamel(property)];
}
