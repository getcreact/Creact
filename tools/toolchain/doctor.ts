import type {Check} from "./check.js";
import allChecks from "./all-checks.js";
import renderTable from "./table.js";

function printFixes(checks: readonly Check[]): void {
  const needsHelp = checks.filter((check) => check.status !== "PASS" && check.fix.length > 0);
  if (needsHelp.length === 0) return;

  console.log("");
  console.log("How to fix");
  for (const check of needsHelp) {
    console.log("");
    console.log(`[${check.status}] ${check.name}`);
    for (const line of check.fix) console.log(`  ${line}`);
  }
}

export default function runDoctor(env: NodeJS.ProcessEnv): number {
  const checks = allChecks(env);

  console.log("creact doctor");
  console.log("");
  for (const line of renderTable(checks)) console.log(line);
  printFixes(checks);

  const blocking = checks.filter((check) => check.required && check.status === "FAIL");
  console.log("");
  if (blocking.length === 0) {
    console.log("All required checks passed. Run `bun run setup` to build.");

    return 0;
  }

  console.log(`${blocking.length} required check(s) failed: ${blocking.map((check) => check.name).join(", ")}`);

  return 1;
}
