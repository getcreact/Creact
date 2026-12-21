const CODE_TO_SDL: Readonly<Record<string, string>> = {
  Escape: "Escape",
  Enter: "Return",
  NumpadEnter: "Keypad Enter",
  Space: "Space",
  Tab: "Tab",
  Backspace: "Backspace",
  Delete: "Delete",
  Insert: "Insert",
  Home: "Home",
  End: "End",
  PageUp: "PageUp",
  PageDown: "PageDown",
  ArrowUp: "Up",
  ArrowDown: "Down",
  ArrowLeft: "Left",
  ArrowRight: "Right",
  Minus: "-",
  Equal: "=",
  BracketLeft: "[",
  BracketRight: "]",
  Backslash: "\\",
  Semicolon: ";",
  Quote: "'",
  Backquote: "`",
  Comma: ",",
  Period: ".",
  Slash: "/",
  IntlBackslash: "\\",
  ShiftLeft: "Left Shift",
  ShiftRight: "Right Shift",
  ControlLeft: "Left Ctrl",
  ControlRight: "Right Ctrl",
  AltLeft: "Left Alt",
  AltRight: "Right Alt",
  MetaLeft: "Left GUI",
  MetaRight: "Right GUI",
  OSLeft: "Left GUI",
  OSRight: "Right GUI",
  CapsLock: "CapsLock",
  NumLock: "Numlock",
  ScrollLock: "ScrollLock",
  PrintScreen: "PrintScreen",
  Pause: "Pause",
  ContextMenu: "Application",
  NumpadAdd: "Keypad +",
  NumpadSubtract: "Keypad -",
  NumpadMultiply: "Keypad *",
  NumpadDivide: "Keypad /",
  NumpadDecimal: "Keypad .",
  NumpadEqual: "Keypad =",
  NumpadComma: "Keypad ,",
};

const KEY_TO_SDL: Readonly<Record<string, string>> = {
  Escape: "Escape",
  Enter: "Return",
  " ": "Space",
  Spacebar: "Space",
  Tab: "Tab",
  Backspace: "Backspace",
  Delete: "Delete",
  Del: "Delete",
  Insert: "Insert",
  Home: "Home",
  End: "End",
  PageUp: "PageUp",
  PageDown: "PageDown",
  ArrowUp: "Up",
  ArrowDown: "Down",
  ArrowLeft: "Left",
  ArrowRight: "Right",
  Up: "Up",
  Down: "Down",
  Left: "Left",
  Right: "Right",
  Shift: "Left Shift",
  Control: "Left Ctrl",
  Alt: "Left Alt",
  Meta: "Left GUI",
  OS: "Left GUI",
  CapsLock: "CapsLock",
  NumLock: "Numlock",
  ScrollLock: "ScrollLock",
  PrintScreen: "PrintScreen",
  Pause: "Pause",
  ContextMenu: "Application",
};

const FUNCTION_KEY = /^F([1-9]|1[0-9]|2[0-4])$/;

function fromCode(code: string): string | null {
  if (!code) return null;

  const direct = CODE_TO_SDL[code];
  if (direct) return direct;

  if (/^Key[A-Z]$/.test(code)) return code.slice(3);

  if (/^Digit[0-9]$/.test(code)) return code.slice(5);

  if (/^Numpad[0-9]$/.test(code)) return `Keypad ${code.slice(6)}`;

  if (FUNCTION_KEY.test(code)) return code;

  return null;
}

function fromKey(key: string): string | null {
  if (!key) return null;

  const direct = KEY_TO_SDL[key];
  if (direct) return direct;

  if (FUNCTION_KEY.test(key)) return key;

  if (key.length === 1) return key.toUpperCase();

  return null;
}

function fromPrintableKey(key: string): string | null {
  if (key.length !== 1) return null;

  const charCode = key.charCodeAt(0);
  if (charCode >= 0x61 && charCode <= 0x7a) return key.toUpperCase();

  if (charCode >= 0x41 && charCode <= 0x5a) return key;

  return null;
}

function fromShiftedSymbol(key: string, shifted: boolean): string | null {
  if (!shifted || key.length !== 1) return null;

  return key.charCodeAt(0) > 0x20 ? key : null;
}

export function sdlKeyName(key: string, code: string, shifted = false): string {
  return fromPrintableKey(key) ?? fromShiftedSymbol(key, shifted) ?? fromCode(code) ?? fromKey(key) ?? key;
}

export function sdlCodeName(key: string, code: string): string {
  return fromCode(code) ?? fromKey(key) ?? code;
}
