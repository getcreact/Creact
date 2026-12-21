import installDetails from "../elements/details.js";
import {installSelectors} from "../install-selectors.js";
import {registerUaRules} from "../style/ua-styles.js";
import {detailsUaRules} from "../style/ua-top-layer.js";
import {installEventDispatch} from "../event-dispatch.js";
import {featureInstalled} from "../features.js";

installEventDispatch();
installSelectors();
registerUaRules(detailsUaRules);
installDetails();
featureInstalled("details");
