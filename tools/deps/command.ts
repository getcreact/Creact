import {writeFileSync} from "node:fs";
import {flag, option, positionals} from "../cli/args.js";
import {isNewer, listRemoteRefs, newestTag, type Pin, PINS_FILE, readPins, resolveRef, tarballSha256, tarballUrl} from "./pins.js";

type Status = "ok" | "outdated" | "fail";

interface Finding {
  readonly name: string;
  readonly status: Status;
  readonly pinned: string;
  readonly latest?: string;
  readonly detail?: string;
}

const USAGE = ["usage:", "  bun run deps:check [--strict] [--hashes] [--markdown <file>]", "  bun run deps:pin <name> <tag-or-branch> [--repo <owner/repo>]"].join("\n");

function short(commit: string): string {
  return commit.slice(0, 12);
}

function pinnedLabel(pin: Pin): string {
  return pin.tag ?? `${pin.branch}@${short(pin.commit)}`;
}

async function checkHash(name: string, pin: Pin): Promise<Finding | null> {
  const actual = await tarballSha256(pin.repo, pin.commit);
  if (actual === pin.sha256) return null;

  return {
    name,
    status: "fail",
    pinned: pinnedLabel(pin),
    detail: `tarball sha256 is ${actual}, the pin says ${pin.sha256}`,
  };
}

function checkBranch(name: string, pin: Pin, head: string | undefined): Finding {
  const pinned = pinnedLabel(pin);
  if (!head) return {name, status: "fail", pinned, detail: `branch ${pin.branch} not found`};

  if (head === pin.commit) return {name, status: "ok", pinned};

  return {name, status: "outdated", pinned, latest: `${pin.branch}@${short(head)}`};
}

function checkTag(name: string, pin: Pin, refs: ReturnType<typeof listRemoteRefs>): Finding {
  const tag = pin.tag ?? "";
  const pinned = pinnedLabel(pin);
  const tagCommit = resolveRef(refs, tag);
  if (!tagCommit) return {name, status: "fail", pinned, detail: `tag ${tag} not found upstream`};

  if (tagCommit !== pin.commit) {
    return {
      name,
      status: "fail",
      pinned,
      detail: `tag ${tag} is ${tagCommit}, the pin says ${pin.commit}`,
    };
  }

  const track = pin.track ?? "";
  const latest = newestTag(refs, track, tag);
  if (latest && isNewer(latest, tag, track)) return {name, status: "outdated", pinned, latest};

  return {name, status: "ok", pinned};
}

async function checkPin(name: string, pin: Pin, verifyHash: boolean): Promise<Finding> {
  try {
    if (verifyHash) {
      const hashFailure = await checkHash(name, pin);
      if (hashFailure) return hashFailure;
    }

    const refs = listRemoteRefs(pin.repo);
    if (pin.tag) return checkTag(name, pin, refs);

    return checkBranch(name, pin, pin.branch ? resolveRef(refs, pin.branch) : undefined);
  } catch (error) {
    return {name, status: "fail", pinned: pinnedLabel(pin), detail: error instanceof Error ? error.message : String(error)};
  }
}

function printFinding(finding: Finding, width: number): void {
  const tag = `[${finding.status}]`.padEnd(11);
  const name = finding.name.padEnd(width);
  const change = finding.latest ? `${finding.pinned} -> ${finding.latest}` : finding.pinned;
  const detail = finding.detail ? `  ${finding.detail}` : "";
  const line = `${tag}${name}  ${change}${detail}`;
  if (finding.status === "fail") {
    console.error(line);

    return;
  }

  console.log(line);
}

function markdownReport(findings: readonly Finding[], pins: Readonly<Record<string, Pin>>): string {
  const outdated = findings.filter((finding) => finding.status === "outdated");
  const rows = outdated.map((finding) => {
    const repo = pins[finding.name]?.repo ?? "";

    return `| ${finding.name} | \`${finding.pinned}\` | \`${finding.latest}\` | https://github.com/${repo} |`;
  });

  return [
    "These pins in `cmake/dependencies.json` are behind upstream.",
    "",
    "| dependency | pinned | latest | upstream |",
    "| --- | --- | --- | --- |",
    ...rows,
    "",
    "Bump one with `bun run deps:pin <name> <tag>` and copy the printed pin into",
    "`cmake/dependencies.json`. See https://getcreact.com/docs/project/contributing.",
    "This issue closes itself once every pin is current.",
    "",
  ].join("\n");
}

async function check(args: readonly string[]): Promise<number> {
  const pins = readPins();
  const verifyHash = flag(args, "hashes");
  const findings = await Promise.all(Object.entries(pins).map(([name, pin]) => checkPin(name, pin, verifyHash)));
  const width = Math.max(...findings.map((finding) => finding.name.length));
  for (const finding of findings) printFinding(finding, width);

  const markdown = option(args, "markdown");
  if (markdown) writeFileSync(markdown, markdownReport(findings, pins));

  const failed = findings.filter((finding) => finding.status === "fail").length;
  const outdated = findings.filter((finding) => finding.status === "outdated").length;
  console.log("");
  console.log(`${findings.length} pin(s): ${outdated} outdated, ${failed} failed`);
  if (failed > 0) return 2;

  if (outdated > 0 && flag(args, "strict")) return 1;

  return 0;
}

async function pinRef(args: readonly string[], name: string | undefined, ref: string | undefined): Promise<number> {
  if (!name || !ref) {
    console.error(USAGE);

    return 2;
  }

  const existing = readPins()[name];
  const repo = option(args, "repo") ?? existing?.repo;
  if (!repo) {
    console.error(`${name} is not in ${PINS_FILE}. Pass --repo <owner/repo>`);

    return 2;
  }

  const refs = listRemoteRefs(repo);
  const isTag = refs.has(`refs/tags/${ref}`);
  const commit = resolveRef(refs, ref);
  if (!commit) {
    console.error(`${ref} is neither a tag nor a branch of ${repo}`);

    return 2;
  }

  const sha256 = await tarballSha256(repo, commit);
  const track = existing?.track;
  const pin: Pin = isTag ? {repo, tag: ref, ...(track ? {track} : {}), commit, sha256} : {repo, branch: ref, commit, sha256};

  console.log(`commit  ${commit}`);
  console.log(`url     ${tarballUrl(repo, commit)}`);
  console.log(`sha256  ${sha256}`);
  console.log("");
  console.log(`Replace "${name}" in cmake/dependencies.json with:`);
  console.log(JSON.stringify({[name]: pin}, null, 2));

  return 0;
}

const VALUE_OPTIONS = ["markdown", "repo"];

export default async function runDeps(args: readonly string[]): Promise<number> {
  const [command, ...rest] = positionals(args, VALUE_OPTIONS);
  if (command === "check") return check(args);

  if (command === "pin") return pinRef(args, rest[0], rest[1]);

  console.error(USAGE);

  return 2;
}
