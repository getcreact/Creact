import installConsole from "../console.js";
import isEngineHost from "../engine-host.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push((globals) => {
  if (isEngineHost(globals)) installConsole(globals);
});
