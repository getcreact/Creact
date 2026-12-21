import {intlSource} from "../codegen.ts";
import type {IntlFile} from "../types.ts";
import collectZones from "./collect.ts";
import {renderHistory, renderZones} from "./render.ts";
import type {ZonesData} from "./types.ts";

const OUT = intlSource("data/zones.ts");
const HISTORY_OUT = intlSource("data/zone-history.ts");

function reportZones({canonical, specs, rules, zoneAliases, utcAliases, history, report}: ZonesData, text: string, historyText: string): void {
  const kinds = `${report.fixedOffset} fixed, ${report.rule} rule, ${report.explicit.length} explicit: ${report.explicit.join(", ")}`;
  const zones = `zones.ts: ${text.length} bytes; ${canonical.length} zones (${kinds}); ${rules.length} rules, ${specs.length} specs, ${zoneAliases.length} aliases + ${utcAliases.length} UTC aliases`;
  console.error(`${zones}; zone-history.ts: ${historyText.length} bytes, ${history.eras.length} histories, ${history.rules.length} rules`);
}

export default function zonesFiles(): IntlFile[] {
  const data = collectZones();
  const text = renderZones(data);
  const historyText = renderHistory(data.history);
  reportZones(data, text, historyText);

  return [
    {path: OUT, content: text, format: true},
    {path: HISTORY_OUT, content: historyText, format: true},
  ];
}
