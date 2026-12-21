import installInputControls from "../elements/controls.js";
import inputUaRules from "../style/ua-inputs.js";
import {installSelectors} from "../install-selectors.js";
import {installSystemValues} from "../style/system-values.js";
import {registerUaRules} from "../style/ua-styles.js";
import {installEventDispatch} from "../event-dispatch.js";
import {featureInstalled} from "../features.js";

installEventDispatch();
installSelectors();
installSystemValues();
registerUaRules(inputUaRules);
installInputControls();
featureInstalled("controls");
