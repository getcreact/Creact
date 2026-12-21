const SIDES = ["top", "right", "bottom", "left"] as const;
const BOX_SHORTHANDS = new Set(["padding", "margin"]);

function expandBox(value: string): Record<(typeof SIDES)[number], string> {
  const [top = "", right = top, bottom = top, left = right] = value.trim().split(/\s+/);

  return {top, right, bottom, left};
}

export class StubStyle {
  props: Record<string, string> = {};

  cssText = "";

  setProperty(name: string, value: string): void {
    if (!BOX_SHORTHANDS.has(name)) {
      this.props[name] = value;

      return;
    }

    const sides = expandBox(value);
    for (const side of SIDES) this.props[`${name}-${side}`] = sides[side];
  }

  removeProperty(name: string): string {
    if (BOX_SHORTHANDS.has(name)) {
      for (const side of SIDES) delete this.props[`${name}-${side}`];
    } else {
      delete this.props[name];
    }

    return "";
  }
}
