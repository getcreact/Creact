export interface CrLocaleParts {
  language: string;
  script?: string;
  region?: string;
  variants: string[];
  attributes: string[];
  unicode: Record<string, string>;
  other: string[];
}

export interface CrCanonicalLocale {
  readonly tag: string;
  readonly parts: CrLocaleParts;
}

export interface CrResolvedLocale {
  locale: string;
  parts: CrLocaleParts;
  dataKey: string;
  language: string;
  unicode: Record<string, string>;
}
