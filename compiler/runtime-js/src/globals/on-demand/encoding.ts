import {installEncoding} from "../encoding/text-codecs.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push(installEncoding);
