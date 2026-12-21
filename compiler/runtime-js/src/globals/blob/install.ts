import {CrBlob} from "../blob.js";
import {installMissing} from "../webidl/define.js";
import {CrFile} from "./file.js";
import defineBlobStream from "./stream.js";

export default function installBlob(globals: object): void {
  defineBlobStream();
  installMissing(globals, {Blob: CrBlob, File: CrFile});
}
