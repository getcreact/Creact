declare const process: {env: {NODE_ENV?: string}};

const installed = new Set<string>();

const reported = new Set<string>();

function namedInSource(name: string): boolean {
  const scanned = (globalThis as {__creactScannedFeatures?: ReadonlySet<string>}).__creactScannedFeatures;

  return !scanned || scanned.has(name);
}

enum MissingReason {
  NotBundled = "missing from this bundle",
  NotNamedInSource = "left out of a production build because nothing in the source names it",
}

function whyMissing(name: string): MissingReason | null {
  if (!installed.has(name)) return MissingReason.NotBundled;

  if (process.env.NODE_ENV !== "production" && !namedInSource(name)) return MissingReason.NotNamedInSource;

  return null;
}

function report(name: string, use: string, why: MissingReason): void {
  if (reported.has(name)) return;

  reported.add(name);
  console.error(`creact: ${use} needs the "${name}" feature, ${why}. Add it to the creact plugin option features.include.`);
}

export function featureInstalled(name: string): void {
  installed.add(name);
}

export function needFeature(name: string, use: string): void {
  const why = reported.has(name) ? null : whyMissing(name);
  if (why !== null) report(name, use, why);
}

export function reportMissingFeature(name: string, use: string): void {
  report(name, use, MissingReason.NotBundled);
}

export function forgetFeatureReports(): void {
  reported.clear();
}
