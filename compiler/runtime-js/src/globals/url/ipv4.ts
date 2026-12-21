const IPV4_DIGITS: Readonly<Record<number, RegExp>> = {
  8: /^[0-7]+$/,
  10: /^[0-9]+$/,
  16: /^[0-9a-fA-F]+$/,
};

function parseIPv4Number(input: string): number | null {
  if (input === "") return null;

  let digits = input;
  let radix = 10;
  if (/^0[xX]/.test(input)) {
    digits = input.slice(2);
    radix = 16;
  } else if (input.length >= 2 && input[0] === "0") {
    digits = input.slice(1);
    radix = 8;
  }
  if (digits === "") return 0;

  return IPV4_DIGITS[radix].test(digits) ? parseInt(digits, radix) : null;
}

export function endsInANumber(input: string): boolean {
  const parts = input.split(".");
  if (parts[parts.length - 1] === "") {
    if (parts.length === 1) return false;

    parts.pop();
  }
  const last = parts[parts.length - 1];

  return /^[0-9]+$/.test(last) || parseIPv4Number(last) !== null;
}

function parseIPv4(input: string): number | null {
  const parts = input.split(".");
  if (parts[parts.length - 1] === "" && parts.length > 1) parts.pop();
  if (parts.length > 4) return null;

  const numbers: number[] = [];
  for (const part of parts) {
    const value = parseIPv4Number(part);
    if (value === null) return null;

    numbers.push(value);
  }
  const last = numbers.pop();
  if (last === undefined || numbers.some((value) => value > 255) || last >= 256 ** (4 - numbers.length)) return null;

  let address = last;
  for (let index = 0; index < numbers.length; index++) address += numbers[index] * 256 ** (3 - index);

  return address;
}

export function ipv4Host(input: string): string | null {
  const address = parseIPv4(input);
  if (address === null) return null;

  return [address >>> 24, (address >>> 16) & 0xff, (address >>> 8) & 0xff, address & 0xff].join(".");
}
