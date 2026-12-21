import {installPerformance} from "../performance.js";
import isEngineHost from "../engine-host.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push((globals) => {
  if (isEngineHost(globals)) installPerformance(globals);
});
