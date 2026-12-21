import type {Logger} from "vite";

export type CrLogLevel = "info" | "warn" | "error";

export type CrLogSink = (level: CrLogLevel, message: string) => void;

export function captureLogger(sink: CrLogSink): Logger {
  return {
    info: (message) => sink("info", message),
    warn: (message) => sink("warn", message),
    warnOnce: (message) => sink("warn", message),
    error: (message) => sink("error", message),
    clearScreen: () => {},
    hasErrorLogged: () => false,
    hasWarned: false,
  };
}

export const SILENT_LOGGER = captureLogger(() => {});
