const MAX_SHARED_LENGTH = 35;

function sharedLength(previous: string, name: string): number {
  let length = 0;
  while (length < MAX_SHARED_LENGTH && length < previous.length && length < name.length && previous[length] === name[length]) length++;

  return length;
}

export default function frontCode(names: readonly string[]): string {
  let previous = "";

  return names
    .map((name) => {
      const shared = sharedLength(previous, name);
      previous = name;

      return shared.toString(36) + name.slice(shared);
    })
    .join("|");
}
