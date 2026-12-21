export default function twoDigits(value: number | string): string {
  return String(value).padStart(2, "0");
}
