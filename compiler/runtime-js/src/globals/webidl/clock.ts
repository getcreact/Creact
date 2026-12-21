export default function performanceNow(): number {
  const performance = (globalThis as {performance?: {now?: () => number}}).performance;

  return typeof performance?.now === "function" ? performance.now() : Date.now();
}
