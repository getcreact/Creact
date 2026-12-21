import type {CrRoutedEvent} from "./types.js";

const KEY_ALIASES: Readonly<Record<string, string>> = {
  Left: "ArrowLeft",
  Right: "ArrowRight",
  Up: "ArrowUp",
  Down: "ArrowDown",
  "Page Up": "PageUp",
  "Page Down": "PageDown",
  Return: "Enter",
  "Keypad Enter": "Enter",
  KP_Enter: "Enter",
  Space: " ",
  Spacebar: " ",
  Esc: "Escape",
};

export default function keyOf(event: CrRoutedEvent): string {
  const key = String(event.key ?? "");

  return KEY_ALIASES[key] ?? key;
}
