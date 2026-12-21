function matchesAt(haystack: Uint8Array, needle: Uint8Array, at: number): boolean {
  for (let offset = 0; offset < needle.length; offset++) if (haystack[at + offset] !== needle[offset]) return false;

  return true;
}

export default function indexOfBytes(haystack: Uint8Array, needle: Uint8Array, from: number): number {
  const [first] = needle;
  if (first === undefined) return -1;

  const last = haystack.length - needle.length;
  for (let index = haystack.indexOf(first, from); index >= 0 && index <= last; index = haystack.indexOf(first, index + 1)) {
    if (matchesAt(haystack, needle, index)) return index;
  }

  return -1;
}
