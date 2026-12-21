import {readFileSync} from "node:fs";
import path from "node:path";

import {buildAppBundle} from "../../src/bundle/build";
import type {CrFeaturesOptions} from "../../src/bundle/types";
import {type CrBundleReport, runBundle} from "./bundle-process";
import {BUILT_RUNTIME_ENTRY, markersIn} from "./on-demand-build";
import {withProject} from "./vite-project";

const FEATURE_FIXTURES = path.resolve(import.meta.dir, "..", "fixtures", "features");

const MOCK_ROOT_PREAMBLE = `import {createRoot, MockBridge} from "@getcreact/creact";
const root = createRoot({bridge: new MockBridge()});
`;

const FEATURE_INSTALLERS: Readonly<Record<string, string>> = {
  handlers: "function installEventDispatch(",
  dom: "function installDom(",
  forms: "function installForms(",
  controls: "function installInputControls(",
  select: "function installSelect(",
  meters: "function installMeters(",
  links: "function installLinks(",
  labels: "function installLabels(",
  dialog: "function installDialog(",
  details: "function installDetails(",
  tooltips: "function installTooltips(",
};

export interface CrBundleRun extends CrBundleReport {
  code: string;
}

async function runEntry(entry: string, features: CrFeaturesOptions): Promise<CrBundleRun> {
  return withProject({}, async (dir) => {
    const {bundlePath} = await buildAppBundle({
      entry,
      outDir: dir,
      mode: "production",
      runtimeJsEntry: BUILT_RUNTIME_ENTRY,
      features,
    });
    const report = await runBundle(bundlePath);

    return {code: readFileSync(bundlePath, "utf8"), ...report};
  });
}

export function runFixture(name: string, features: CrFeaturesOptions = {}): Promise<CrBundleRun> {
  return runEntry(path.join(FEATURE_FIXTURES, `${name}.tsx`), features);
}

export function runSource(source: string, features: CrFeaturesOptions = {}): Promise<CrBundleRun> {
  const files = {"entry.tsx": `${MOCK_ROOT_PREAMBLE}${source}\n`};

  return withProject(files, (dir) => runEntry(path.join(dir, "entry.tsx"), features));
}

export function missingFeatureError(use: string, feature: string): string {
  return `creact: ${use} needs the "${feature}" feature, missing from this bundle. Add it to the creact plugin option features.include.`;
}

export function installedFeatures(code: string): string[] {
  return markersIn(code, FEATURE_INSTALLERS);
}
