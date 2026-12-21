import type {GeneratedFile} from "../types.js";
import {assertLongFormsEncoded, lengthPrefixedFrames} from "./output.js";
import {SeededRandom} from "./random.js";
import {FixtureRecorder} from "./recorder.js";
import {recordRecoveryScenario} from "./recovery-scenario.js";
import {recordScenario} from "./scenario.js";
import {TranscriptEngine} from "./transcript.js";

const SEED = 0x0c9eac7;

const RECOVERY_REJECTIONS = 2;

const FIXTURE_DIR = "runtime/tests/unit/fixtures";

function fixture(name: string, content: Uint8Array): GeneratedFile {
  return {path: `${FIXTURE_DIR}/${name}`, content};
}

function operationLog(recorder: FixtureRecorder): Uint8Array {
  return new TextEncoder().encode(`${recorder.log.join("\n")}\n`);
}

function casesFixtures(): GeneratedFile[] {
  const recorder = new FixtureRecorder();
  recordScenario(recorder, new SeededRandom(SEED));
  assertLongFormsEncoded(recorder.frames);

  return [fixture("ring_cases.log", operationLog(recorder)), fixture("ring_cases.bin", lengthPrefixedFrames(recorder.frames))];
}

function recordSilently(record: () => void): void {
  const error = console.error;
  console.error = () => {};
  try {
    record();
  } finally {
    console.error = error;
  }
}

function recoveryFixtures(): GeneratedFile[] {
  const engine = new TranscriptEngine();
  const recorder = new FixtureRecorder(engine);
  recordSilently(() => recordRecoveryScenario(recorder, engine));
  if (engine.rejectedFrames !== RECOVERY_REJECTIONS) {
    throw new Error(`ring-fixtures: expected ${RECOVERY_REJECTIONS} rejected flushes`);
  }

  return [fixture("ring_recovery.log", operationLog(recorder)), fixture("ring_recovery.bin", engine.serialize())];
}

export default function ringFixtureFiles(): GeneratedFile[] {
  return [...casesFixtures(), ...recoveryFixtures()];
}
