#ifndef CREACT_ENGINE_BINDINGS_CRYPTO_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_CRYPTO_BINDINGS_H

#include <quickjs.h>

namespace creact {
    void installCryptoBindings(JSContext *ctx, JSValueConst platform);
}

#endif
