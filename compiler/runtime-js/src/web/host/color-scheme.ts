import type {CrColorScheme} from "../../reconciler/style/types.js";
import type {CrDomMediaQueryList, CrDomWindow} from "../types.js";

const DARK_QUERY = "(prefers-color-scheme: dark)";

function schemeOf(query: CrDomMediaQueryList): CrColorScheme {
  return query.matches ? "dark" : "light";
}

export class ColorSchemeWatcher {
  private readonly query: CrDomMediaQueryList;

  constructor(
    window: CrDomWindow,
    private readonly onChange: (scheme: CrColorScheme) => void,
  ) {
    this.query = window.matchMedia(DARK_QUERY);
    this.query.addEventListener?.("change", this.notify);
  }

  get scheme(): CrColorScheme {
    return schemeOf(this.query);
  }

  dispose(): void {
    this.query.removeEventListener?.("change", this.notify);
  }

  private notify = (): void => {
    this.onChange(this.scheme);
  };
}

export function preferredColorScheme(window: CrDomWindow): CrColorScheme {
  return schemeOf(window.matchMedia(DARK_QUERY));
}
