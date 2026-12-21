import installMeters from "../elements/meters.js";
import meterUaRules from "../style/ua-meters.js";
import {installSelectors} from "../install-selectors.js";
import {installSystemValues} from "../style/system-values.js";
import {registerUaRules} from "../style/ua-styles.js";
import {featureInstalled} from "../features.js";

installSelectors();
installSystemValues();
registerUaRules(meterUaRules);
installMeters();
featureInstalled("meters");
