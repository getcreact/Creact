const HEX: readonly string[] = Array.from({length: 256}, (_, byte) => byte.toString(16).padStart(2, "0"));

export const UUID_BYTES = 16;

function markVersion4(bytes: Uint8Array): void {
  bytes[6] = (bytes[6] & 0x0f) | 0x40;
  bytes[8] = (bytes[8] & 0x3f) | 0x80;
}

function startsUuidGroup(byteIndex: number): boolean {
  return byteIndex === 4 || byteIndex === 6 || byteIndex === 8 || byteIndex === 10;
}

export function uuidV4(bytes: Uint8Array): string {
  markVersion4(bytes);
  let uuid = "";
  for (let i = 0; i < UUID_BYTES; i++) {
    if (startsUuidGroup(i)) uuid += "-";
    uuid += HEX[bytes[i]];
  }

  return uuid;
}
