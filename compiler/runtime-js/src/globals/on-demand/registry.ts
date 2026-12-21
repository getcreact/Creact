import type {CrMutableGlobal} from "../types.js";

export const onDemandInstallers: ((globals: CrMutableGlobal) => void)[] = [];
