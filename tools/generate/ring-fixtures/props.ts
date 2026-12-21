import type {SeededRandom} from "./random.js";

export const PRIMITIVE_TYPES = ["box", "text", "image", "nineslice", "sprite", "textinput"] as const;

const COLORS = ["#3b82f6", "#111827", "#ff0000", "#00ff8080", "white", "black"] as const;
const FLEX_DIRECTIONS = ["row", "column", "row-reverse", "column-reverse"] as const;
const ALIGNS = ["flex-start", "center", "flex-end", "stretch"] as const;
const JUSTIFY = ["flex-start", "center", "space-between", "space-around"] as const;
const WEIGHTS = [300, 400, 500, 700, 900] as const;
const CURSORS = ["default", "pointer", "text"] as const;
const TEXT_ALIGNS = ["left", "center", "right"] as const;
const WORDS = ["alpha", "beta", "gamma", "delta", "epsilon", "hello éü world"] as const;

type FixtureProps = Record<string, unknown>;

function addLayoutProps(props: FixtureProps, random: SeededRandom): void {
  props.flexDirection = random.pick(FLEX_DIRECTIONS);
  props.width = random.chance(0.5) ? 40 + random.int(200) : `${10 + random.int(80)}%`;
  props.height = 20 + random.int(120);
  props.backgroundColor = random.pick(COLORS);
  if (random.chance(0.6)) props.opacity = random.rounded(1000, 1000);

  if (random.chance(0.5)) props.padding = 2 * random.int(8);

  if (random.chance(0.4)) props.margin = random.int(12);

  if (random.chance(0.4)) props.borderWidth = random.rounded(40, 10);

  if (random.chance(0.4)) props.borderColor = random.pick(COLORS);

  if (random.chance(0.4)) props.borderRadius = random.rounded(240, 10);

  if (random.chance(0.5)) props.alignItems = random.pick(ALIGNS);

  if (random.chance(0.5)) props.justifyContent = random.pick(JUSTIFY);

  if (random.chance(0.3)) props.flexGrow = random.int(3);

  if (random.chance(0.3)) props.gap = random.int(16);

  if (random.chance(0.2)) props.zIndex = random.rounded(50, 10);

  if (random.chance(0.2)) props.cursor = random.pick(CURSORS);

  if (random.chance(0.2)) props.height = null;

  if (random.chance(0.25)) props.class = [random.pick(WORDS), random.pick(WORDS)];

  if (random.chance(0.2)) props.transform = `translate(${random.int(20)}px, 4px) scale(1.5)`;
}

function addTextProps(props: FixtureProps, random: SeededRandom): void {
  props.text = random.pick(WORDS);
  props.color = random.pick(COLORS);
  props.fontSize = 8 + random.int(30);
  props.fontWeight = random.pick(WEIGHTS);
  if (random.chance(0.4)) props.textAlign = random.pick(TEXT_ALIGNS);
}

function addTextInputProps(props: FixtureProps, random: SeededRandom): void {
  props.placeholder = random.pick(WORDS);
  props.focused = random.chance(0.5);
}

function addImageProps(props: FixtureProps, random: SeededRandom): void {
  props.src = `sprites/tile-${random.int(8)}.png`;
  if (random.chance(0.5)) props.uv = [0, 0, random.rounded(100, 100), 0.25];

  if (random.chance(0.4)) props.assetSize = [64, 64];
}

function isImageType(type: string): boolean {
  return type === "image" || type === "sprite" || type === "nineslice";
}

export function randomProps(random: SeededRandom, type: string, depth: number): FixtureProps {
  const props: FixtureProps = {};
  addLayoutProps(props, random);
  if (type === "text" || type === "textinput") addTextProps(props, random);

  if (type === "textinput") addTextInputProps(props, random);

  if (isImageType(type)) addImageProps(props, random);

  if (type === "nineslice") props.slices = [4, 4, 4, 4];

  if (depth === 0) props.position = "relative";

  return props;
}

export function longFormProps(shortFormLimit: number): FixtureProps {
  const words = Array.from({length: 60}, (_, i) => `long-${i}`);

  return {
    text: words.join(" "),
    placeholder: "",
    uv: Array.from({length: shortFormLimit + 44}, (_, i) => i / 4),
    class: Array.from({length: shortFormLimit + 4}, (_, i) => `c${i}`),
  };
}
