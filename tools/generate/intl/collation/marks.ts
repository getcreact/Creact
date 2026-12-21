import {ACCENT, character, charactersIn, equalGroups} from "./characters.ts";

function audibleMarks(): string[] {
  const marks = charactersIn([[0x300, 0x36f]], (char) => char.normalize("NFD") === char && char !== character(0x34f));
  marks.push(character(0x3099), character(0x309a));

  return marks.filter((mark) => ACCENT.compare(`o${mark}`, "o") !== 0);
}

export function marks(): string {
  let order = "";
  let expansionPlaced = false;
  const groups = equalGroups(
    audibleMarks().map((mark) => `o${mark}`),
    ACCENT,
  );
  for (const group of groups) {
    const mark = (group[0] ?? "").slice(1);
    if (!expansionPlaced && ACCENT.compare(`a${mark}e`, "æ") > 0) {
      order += character(0);
      expansionPlaced = true;
    }
    order += group.length > 1 ? `(${group.map((text) => text.slice(1)).join("")})` : mark;
  }

  return order;
}
