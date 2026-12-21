import {installIntl} from "../intl/install-intl.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push((globals) => installIntl(globals as Record<string, unknown>));
