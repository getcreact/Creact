import type {CrBlob} from "../blob.js";
import {uuidV4} from "../uuid.js";
import {randomBytes} from "../webidl/bytes.js";
import {withoutFragment} from "../webidl/location.js";

const blobUrls = new Map<string, CrBlob>();

export const blobUrlRegistry = {
  register(blob: CrBlob): string {
    const url = `blob:creact/${uuidV4(randomBytes(16))}`;
    blobUrls.set(url, blob);

    return url;
  },

  revoke(url: string): void {
    blobUrls.delete(String(url));
  },

  get(url: string): CrBlob | undefined {
    return blobUrls.get(withoutFragment(String(url)));
  },
};
