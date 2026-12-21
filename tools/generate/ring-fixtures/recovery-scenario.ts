import {OP_APPEND_CHILD, OP_SET_PROPS} from "../../../compiler/runtime-js/src/reconciler/wire/opcodes.js";
import type {FixtureRecorder} from "./recorder.js";
import type {TranscriptEngine} from "./transcript.js";
import wireAt from "./wire-at.js";

const CARD_COUNT = 6;

const REJECTED_CARD = 2;

function cardProps(index: number, round: number): Record<string, unknown> {
  return {
    width: `${11 + index + round}%`,
    height: 30 + round,
    backgroundColor: `#1${index}2${round}3${index}`,
    borderColor: "#a1b2c3",
    borderWidth: 1,
    customRecoveryKey: round,
    class: ["card", `card-${index}`],
  };
}

function buildCards(recorder: FixtureRecorder, root: number): number[] {
  const cards: number[] = [];
  for (let index = 0; index < CARD_COUNT; index++) {
    const card = recorder.create("box");
    recorder.setProps(card, cardProps(index, 0));
    recorder.appendChild(root, card);
    cards.push(card);
  }

  return cards;
}

function restyleCards(recorder: FixtureRecorder, cards: readonly number[], round: number): void {
  for (const [index, card] of cards.entries()) recorder.setProps(card, cardProps(index, round));
}

export function recordRecoveryScenario(recorder: FixtureRecorder, engine: TranscriptEngine): void {
  const root = recorder.create("box");
  recorder.setProps(root, {flexDirection: "row", flexWrap: "wrap", width: 1280, height: 720});
  recorder.setRoot(root);
  const cards = buildCards(recorder, root);
  recorder.flush();

  engine.rejectOnce((command) => command.op === OP_SET_PROPS && command.words[0] === cards[REJECTED_CARD]);
  restyleCards(recorder, cards, 1);
  recorder.insertBefore(root, wireAt(cards, CARD_COUNT - 1), wireAt(cards, 0));
  recorder.flush();

  restyleCards(recorder, cards, 2);
  engine.rejectOnce((command) => command.op === OP_APPEND_CHILD);
  const late = recorder.create("text");
  recorder.setProps(late, {text: "late", color: "#fedcba", customRecoveryKey: 9});
  recorder.appendChild(root, late);
  recorder.destroy(wireAt(cards, 1));
  recorder.flush();

  restyleCards(recorder, cards.slice(2), 3);
  recorder.flush();
}
