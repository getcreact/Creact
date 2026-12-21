import {createHash} from "node:crypto";
import {readFileSync} from "node:fs";
import {join} from "node:path";
import {capture, repoRoot} from "../system/process.js";

export const PINS_FILE = join(repoRoot, "cmake", "dependencies.json");

export interface Pin {
  readonly repo: string;
  readonly commit: string;
  readonly sha256: string;
  readonly tag?: string;
  readonly track?: string;
  readonly branch?: string;
}

type Pins = Record<string, Pin>;

type RemoteRefs = Map<string, string>;

const RELEASE_TAG = /^\D*(\d+(?:\.\d+)*)$/;

export function readPins(): Pins {
  return JSON.parse(readFileSync(PINS_FILE, "utf8")) as Pins;
}

export function tarballUrl(repo: string, commit: string): string {
  return `https://github.com/${repo}/archive/${commit}.tar.gz`;
}

export function parseLsRemote(output: string): RemoteRefs {
  const refs: RemoteRefs = new Map();
  const peeled: RemoteRefs = new Map();
  for (const line of output.split("\n")) {
    const [sha, ref] = line.trim().split(/\s+/);
    if (!sha || !ref) continue;

    if (ref.endsWith("^{}")) {
      peeled.set(ref.slice(0, -3), sha);
      continue;
    }

    refs.set(ref, sha);
  }

  for (const [ref, sha] of peeled) refs.set(ref, sha);

  return refs;
}

export function listRemoteRefs(repo: string): RemoteRefs {
  const listed = capture("git", ["ls-remote", "--tags", "--heads", `https://github.com/${repo}.git`]);
  if (!listed.ok) throw new Error(`git ls-remote ${repo} failed: ${listed.stderr.trim()}`);

  return parseLsRemote(listed.stdout);
}

export function resolveRef(refs: RemoteRefs, ref: string): string | undefined {
  return refs.get(`refs/tags/${ref}`) ?? refs.get(`refs/heads/${ref}`);
}

function releaseNumbers(tag: string, track: string): number[] | null {
  if (!tag.startsWith(track)) return null;

  const match = RELEASE_TAG.exec(tag);
  if (!match?.[1]) return null;

  return match[1].split(".").map(Number);
}

function compareNumbers(a: readonly number[], b: readonly number[]): number {
  for (let i = 0; i < Math.max(a.length, b.length); i++) {
    const diff = (a[i] ?? 0) - (b[i] ?? 0);
    if (diff !== 0) return diff;
  }

  return 0;
}

export function newestTag(refs: RemoteRefs, track: string, pinned: string): string | undefined {
  const shape = releaseNumbers(pinned, track)?.length;
  let best: {tag: string; numbers: number[]} | undefined;
  for (const ref of refs.keys()) {
    if (!ref.startsWith("refs/tags/")) continue;

    const tag = ref.slice("refs/tags/".length);
    const numbers = releaseNumbers(tag, track);
    if (!numbers || numbers.length !== shape) continue;

    if (!best || compareNumbers(numbers, best.numbers) > 0) best = {tag, numbers};
  }

  return best?.tag;
}

export function isNewer(candidate: string, pinned: string, track: string): boolean {
  const candidateNumbers = releaseNumbers(candidate, track);
  const pinnedNumbers = releaseNumbers(pinned, track);
  if (!candidateNumbers || !pinnedNumbers) return candidate !== pinned;

  return compareNumbers(candidateNumbers, pinnedNumbers) > 0;
}

export async function tarballSha256(repo: string, commit: string): Promise<string> {
  const response = await fetch(tarballUrl(repo, commit));
  if (!response.ok) {
    throw new Error(`download ${tarballUrl(repo, commit)} failed: HTTP ${response.status}`);
  }

  const bytes = new Uint8Array(await response.arrayBuffer());

  return createHash("sha256").update(bytes).digest("hex");
}
