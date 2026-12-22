import path from "node:path";

import {type CrBundleReport, runBundle} from "./bundle-process";
import {BUILT_RUNTIME_ENTRY, PLUGIN_DIR, viteBundleCode} from "./on-demand-build";
import {buildProject, withProject} from "./vite-project";

export const CARD_MAIN = `import {createRoot} from "@getcreact/creact";
import "./app.css";
createRoot().render({type: "box", props: {className: "card"}});
`;

export const STYLED_PREAMBLE = `import {createRoot, MockBridge} from "@getcreact/creact";
import {jsx} from "@getcreact/creact/jsx-runtime";
import "./app.css";
const root = createRoot({bridge: new MockBridge()});
`;

export const NESTED_CARD_MAIN = `${STYLED_PREAMBLE}const card = jsx("box", {className: "card"});
root.render(jsx("box", {className: "dark", children: card}));
`;

export const PLAIN_CSS = `.card { width: 10px; }\n`;

export const MEDIA_CSS = `${PLAIN_CSS}@media (min-width: 600px) { .card { width: 20px; } }\n`;

export const DESCENDANT_CSS = `${PLAIN_CSS}.dark .card { width: 30px; }\n`;

export interface CrStyledRun extends CrBundleReport {
  code: string;
}

export function cardBundle(css: string, mode = "production"): Promise<string> {
  return viteBundleCode({"main.ts": CARD_MAIN, "app.css": css}, {}, {mode});
}

export async function runStyledProject(main: string, css: string): Promise<CrStyledRun> {
  const project = await buildProject({"main.ts": main, "app.css": css}, {runtimeJsEntry: BUILT_RUNTIME_ENTRY}, {root: PLUGIN_DIR});
  const files = {"app.bundle.mjs": project.code, "styles.json": JSON.stringify(project.styles)};

  return withProject(files, async (dir) => {
    const report = await runBundle(path.join(dir, "app.bundle.mjs"), path.join(dir, "styles.json"));

    return {code: project.code, ...report};
  });
}

export function createdProp(run: CrStyledRun, name: string): unknown[] {
  return run.created.map((node) => node.props[name]);
}

export function updatedProp(run: CrStyledRun, name: string): unknown[] {
  return run.updated.map((node) => node.props[name]);
}
