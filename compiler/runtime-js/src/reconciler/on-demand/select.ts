import installSelect from "../elements/select.js";
import {selectUaRules} from "../style/ua-select.js";
import {installSelectors} from "../install-selectors.js";
import {installSystemValues} from "../style/system-values.js";
import {registerUaRules} from "../style/ua-styles.js";
import {installEventDispatch} from "../event-dispatch.js";
import {featureInstalled} from "../features.js";

installEventDispatch();
installSelectors();
installSystemValues();
registerUaRules(selectUaRules);
installSelect();
featureInstalled("select");
