const TAG_FEATURES: Readonly<Record<string, string>> = {
  form: "forms",
  button: "forms",
  textarea: "forms",
  input: "controls",
  select: "select",
  progress: "meters",
  meter: "meters",
  label: "labels",
  dialog: "dialog",
  details: "details",
  summary: "details",
};

const DEFAULT_STYLED_TAGS: ReadonlySet<string> = new Set("h1 h2 h3 h4 h5 h6 strong b em i cite u s code kbd pre small mark hr a".split(" "));

export default function featureOfTag(tag: string): string | undefined {
  return TAG_FEATURES[tag] ?? (DEFAULT_STYLED_TAGS.has(tag) ? "selectors" : undefined);
}
