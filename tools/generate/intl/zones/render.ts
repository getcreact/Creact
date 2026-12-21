import {stringConst} from "../codegen.ts";
import {METAZONES} from "../metazones.ts";
import frontCode from "./front-code.ts";
import type {ZoneHistory, ZonesData} from "./types.ts";

function listConst(name: string, values: readonly string[]): string {
  return `export const ${name}: readonly string[] = ${JSON.stringify(values)};`;
}

function base36List(indexes: readonly number[]): string {
  return indexes.map((index) => index.toString(36)).join(".");
}

export function renderZones({canonical, zoneSpec, specs, rules, explicit, zoneAliases, utcAliases}: ZonesData): string {
  const consts = [
    listConst(
      "ZONE_METAZONES",
      METAZONES.map(([id]) => id),
    ),
    stringConst("ZONE_NAMES", frontCode(canonical)),
    stringConst("ZONE_SPEC", base36List(zoneSpec)),
    listConst("ZONE_SPECS", specs),
    listConst("ZONE_RULES", rules),
    listConst("ZONE_EXPLICIT", explicit),
    stringConst("ZONE_ALIASES", frontCode(zoneAliases.map(([name]) => name))),
    stringConst("ZONE_ALIAS_TARGET", base36List(zoneAliases.map(([, target]) => canonical.indexOf(target)))),
    listConst("UTC_ALIASES", utcAliases),
  ];

  return `${consts.join("\n\n")}\n`;
}

export function renderHistory({rules, eras, index}: ZoneHistory): string {
  const consts = [listConst("ZONE_ERA_RULES", rules), listConst("ZONE_ERAS", eras), stringConst("ZONE_ERA_INDEX", base36List(index))];

  return `${consts.join("\n\n")}\n`;
}
