export default function fetchError(reason: string): TypeError {
  return new TypeError(`Failed to fetch: ${reason}`);
}
