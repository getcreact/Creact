import twoDigits from "../two-digits.js";

const MINUTE = 60000;
const HOUR = 3600000;

function clockTime(milliseconds: number): string {
  const hours = Math.floor(milliseconds / HOUR);
  const minutes = Math.floor((milliseconds % HOUR) / MINUTE);
  const [seconds, fraction] = ((milliseconds % MINUTE) / 1000).toFixed(3).split(".");
  const lead = hours !== 0 ? `${hours}:${twoDigits(minutes)}` : `${minutes}`;

  return `${lead}:${twoDigits(seconds)}.${fraction} (${hours !== 0 ? "h:m" : ""}m:ss.mmm)`;
}

export default function formatElapsedTime(milliseconds: number): string {
  if (milliseconds >= MINUTE) return clockTime(milliseconds);
  if (milliseconds >= 1000) return `${(milliseconds / 1000).toFixed(3)}s`;

  return `${Number(milliseconds.toFixed(3))}ms`;
}
