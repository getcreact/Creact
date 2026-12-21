import collationFiles from "./collation/files.ts";
import datesFiles from "./dates/files.ts";
import listsFiles from "./lists.ts";
import localeInfoFiles from "./locale-info/files.ts";
import numbersFiles from "./numbers/files.ts";
import type {IntlFile} from "./types.ts";
import zonesFiles from "./zones/files.ts";

function intlGenerators(datesCache: string | undefined): Readonly<Record<string, () => IntlFile[]>> {
  return {
    collation: collationFiles,
    dates: () => datesFiles(datesCache),
    lists: listsFiles,
    "locale-info": localeInfoFiles,
    numbers: numbersFiles,
    zones: zonesFiles,
  };
}

const generators = intlGenerators(process.env.GEN_DATES_CACHE);
const generate = generators[process.argv[2] ?? ""];
if (!generate) throw new Error(`intl: expected one of ${Object.keys(generators).join(", ")}`);

process.stdout.write(JSON.stringify(generate()));
