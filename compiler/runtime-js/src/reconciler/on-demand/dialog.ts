import installDialog from "../elements/dialog.js";
import {installSelectors} from "../install-selectors.js";
import {registerUaRules} from "../style/ua-styles.js";
import {dialogUaRules} from "../style/ua-top-layer.js";
import {installEventDispatch} from "../event-dispatch.js";
import {featureInstalled} from "../features.js";

installEventDispatch();
installSelectors();
registerUaRules(dialogUaRules);
installDialog();
featureInstalled("dialog");
