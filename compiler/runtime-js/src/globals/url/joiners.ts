import {codePoints} from "./code-points.js";

const ZERO_WIDTH_NON_JOINER = 0x200c;
const ZERO_WIDTH_JOINER = 0x200d;
const COMBINING_CLASS_8_MARK = "゙";
const COMBINING_CLASS_10_MARK = "ְ";
const TRANSPARENT_MARK = /\p{Mn}/u;
const JOINING_LETTER =
  /[\p{Script=Arabic}\p{Script=Syriac}\p{Script=Nko}\p{Script=Mongolian}\p{Script=Mandaic}\p{Script=Manichaean}\p{Script=Psalter_Pahlavi}\p{Script=Adlam}\p{Script=Hanifi_Rohingya}\p{Script=Sogdian}\p{Script=Old_Uyghur}\p{Script=Phags_Pa}]/u;

function isVirama(codePoint: number): boolean {
  const mark = String.fromCodePoint(codePoint);

  return (
    `${COMBINING_CLASS_10_MARK}${mark}`.normalize("NFD") === `${mark}${COMBINING_CLASS_10_MARK}` && `${mark}${COMBINING_CLASS_8_MARK}`.normalize("NFD") === `${COMBINING_CLASS_8_MARK}${mark}`
  );
}

function hasJoiningNeighbour(points: readonly number[], from: number, direction: number): boolean {
  let index = from;
  while (index >= 0 && index < points.length && TRANSPARENT_MARK.test(String.fromCodePoint(points[index]))) index += direction;

  return index >= 0 && index < points.length && JOINING_LETTER.test(String.fromCodePoint(points[index]));
}

function joinerAllowed(points: readonly number[], index: number): boolean {
  if (index > 0 && isVirama(points[index - 1])) return true;

  return points[index] === ZERO_WIDTH_NON_JOINER && hasJoiningNeighbour(points, index - 1, -1) && hasJoiningNeighbour(points, index + 1, 1);
}

export function hasValidJoiners(label: string): boolean {
  const points = codePoints(label);

  return points.every((point, index) => (point !== ZERO_WIDTH_JOINER && point !== ZERO_WIDTH_NON_JOINER) || joinerAllowed(points, index));
}
