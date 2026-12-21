const SHORTHANDS = [
  "animation",
  "background",
  "border",
  "borderImage",
  "flex",
  "flexFlow",
  "font",
  "gridArea",
  "listStyle",
  "mask",
  "outline",
  "overflow",
  "placeContent",
  "placeItems",
  "placeSelf",
  "textDecoration",
  "transition",
];

const EDGE_SHORTHANDS = ["borderColor", "borderRadius", "borderStyle", "borderWidth", "gap", "inset", "margin", "padding"];

const AXIS_AND_SIDE_SHORTHANDS = [
  "borderBottom",
  "borderLeft",
  "borderRight",
  "borderTop",
  "marginHorizontal",
  "marginVertical",
  "marginX",
  "marginY",
  "paddingHorizontal",
  "paddingVertical",
  "paddingX",
  "paddingY",
];

const SIDES = ["Top", "Right", "Bottom", "Left"] as const;

const CORNERS = ["TopLeft", "TopRight", "BottomRight", "BottomLeft"] as const;

function sided(prefix: string, suffix = ""): string[] {
  return SIDES.map((side) => `${prefix}${side}${suffix}`);
}

function boxLonghands(prefix: "padding" | "margin"): string[] {
  return [...sided(prefix), `${prefix}X`, `${prefix}Y`, `${prefix}Horizontal`, `${prefix}Vertical`];
}

function borderSide(side: string): string[] {
  return [`border${side}Width`, `border${side}Style`, `border${side}Color`];
}

export const SHORTHAND_LONGHANDS: Readonly<Record<string, readonly string[]>> = {
  padding: boxLonghands("padding"),
  paddingX: ["paddingLeft", "paddingRight"],
  paddingHorizontal: ["paddingLeft", "paddingRight"],
  paddingY: ["paddingTop", "paddingBottom"],
  paddingVertical: ["paddingTop", "paddingBottom"],
  margin: boxLonghands("margin"),
  marginX: ["marginLeft", "marginRight"],
  marginHorizontal: ["marginLeft", "marginRight"],
  marginY: ["marginTop", "marginBottom"],
  marginVertical: ["marginTop", "marginBottom"],
  inset: ["top", "right", "bottom", "left"],
  gap: ["rowGap", "columnGap"],
  borderWidth: sided("border", "Width"),
  borderColor: sided("border", "Color"),
  borderStyle: sided("border", "Style"),
  borderRadius: CORNERS.map((corner) => `border${corner}Radius`),
  border: ["borderWidth", "borderStyle", "borderColor", ...SIDES.flatMap(borderSide), ...sided("border")],
  borderTop: borderSide("Top"),
  borderRight: borderSide("Right"),
  borderBottom: borderSide("Bottom"),
  borderLeft: borderSide("Left"),
  outline: ["outlineWidth", "outlineStyle", "outlineColor"],
  flex: ["flexGrow", "flexShrink", "flexBasis"],
  flexFlow: ["flexDirection", "flexWrap"],
  overflow: ["overflowX", "overflowY"],
  placeContent: ["alignContent", "justifyContent"],
  placeItems: ["alignItems", "justifyItems"],
  placeSelf: ["alignSelf", "justifySelf"],
  background: ["backgroundColor", "backgroundImage"],
  font: ["fontStyle", "fontWeight", "fontSize", "lineHeight", "fontFamily"],
  textDecoration: ["textDecorationLine", "textDecorationColor"],
  transition: ["transitionProperty", "transitionDuration", "transitionTimingFunction", "transitionDelay"],
  animation: ["animationName", "animationDuration", "animationTimingFunction", "animationDelay", "animationIterationCount", "animationDirection", "animationFillMode", "animationPlayState"],
};

const CASCADE_TIERS: readonly (readonly string[])[] = [SHORTHANDS, EDGE_SHORTHANDS, AXIS_AND_SIDE_SHORTHANDS];

const LONGHAND_TIER = CASCADE_TIERS.length;

const CASCADE_RANK = new Map<string, number>(CASCADE_TIERS.flatMap((keys, tier) => keys.map((key) => [key, tier] as const)));

export function cascadeRank(key: string): number {
  return CASCADE_RANK.get(key) ?? LONGHAND_TIER;
}

export function cascadeCompare(a: string, b: string): number {
  const rankA = cascadeRank(a);
  const rankB = cascadeRank(b);
  if (rankA !== rankB) return rankA - rankB;

  return a < b ? -1 : a > b ? 1 : 0;
}

export function cascadeStringify(value: unknown): string {
  return JSON.stringify(sortDeep(value, new WeakSet<object>()));
}

type CrPropRecord = Record<string, unknown>;

function isNestedRecord(value: unknown): boolean {
  return value !== null && typeof value === "object" && !Array.isArray(value);
}

export function isCascadeSorted(keys: readonly string[]): boolean {
  let previous = keys[0] ?? "";
  for (let i = 1; i < keys.length; i++) {
    const key = keys[i] ?? "";
    if (cascadeCompare(previous, key) > 0) return false;

    previous = key;
  }

  return true;
}

function pickInOrder(record: CrPropRecord, keys: readonly string[], map: (value: unknown) => unknown): CrPropRecord {
  const out: CrPropRecord = {};
  for (const key of keys) out[key] = map(record[key]);

  return out;
}

function sortFlat(record: CrPropRecord, keys: string[]): CrPropRecord {
  if (isCascadeSorted(keys)) return record;

  keys.sort(cascadeCompare);

  return pickInOrder(record, keys, (value) => value);
}

function sortDeep(value: unknown, seen: WeakSet<object>): unknown {
  if (value === null || typeof value !== "object" || Array.isArray(value)) return value;

  const record = value as CrPropRecord;
  const keys = Object.keys(record);
  if (!keys.some((key) => isNestedRecord(record[key]))) return sortFlat(record, keys);

  if (seen.has(record)) return undefined;

  seen.add(record);
  keys.sort(cascadeCompare);
  const out = pickInOrder(record, keys, (entry) => sortDeep(entry, seen));
  seen.delete(record);

  return out;
}
