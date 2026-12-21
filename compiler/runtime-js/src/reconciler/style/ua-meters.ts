import {MeterPart, MeterRegion} from "../elements/types.js";
import {CONTROL_PART, ControlColor} from "./ua-control-parts.js";
import {attrRule, type CrUaRule, uaRule} from "./ua-rule.js";

export default function meterUaRules(): readonly CrUaRule[] {
  return [
    uaRule("progress", {
      display: "flex",
      flexShrink: 0,
      width: 160,
      height: 10,
      borderRadius: 5,
      overflow: "hidden",
      backgroundColor: ControlColor.Track,
    }),
    uaRule(MeterPart.ProgressValue, {
      ...CONTROL_PART,
      height: "100%",
      borderRadius: 5,
      backgroundColor: ControlColor.UsedAccent,
    }),
    uaRule("meter", {
      display: "flex",
      flexShrink: 0,
      width: 80,
      height: 16,
      borderRadius: 8,
      overflow: "hidden",
      backgroundColor: ControlColor.Track,
    }),
    uaRule(MeterPart.MeterValue, {...CONTROL_PART, height: "100%", backgroundColor: "#107c10"}),
    attrRule(MeterPart.MeterValue, "data-region", {backgroundColor: "#ffb900"}, MeterRegion.Suboptimum),
    attrRule(MeterPart.MeterValue, "data-region", {backgroundColor: "#e81123"}, MeterRegion.Bad),
  ];
}
