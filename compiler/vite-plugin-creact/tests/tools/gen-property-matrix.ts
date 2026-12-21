import {join} from "node:path";

import {propertyMatrixDigests} from "../support/property-matrix";
import {writeFormatted} from "./write-formatted";

writeFormatted(join(import.meta.dir, "..", "fixtures", "property-matrix-expected.json"), JSON.stringify(propertyMatrixDigests(), null, 2));
