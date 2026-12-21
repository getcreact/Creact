#include "host/c_adapters.h"

#include "host/c_boundary.h"

#include <memory>
#include <utility>

namespace creact {
    namespace {
        using QueryDone = std::function<void(bool, std::string)>;

        void completeQuery(void *doneUser, bool ok, const char *json, size_t len) {
            std::unique_ptr<QueryDone> done(static_cast<QueryDone *>(doneUser));
            dropExceptions("a query completion", [&] {
                if (*done) (*done)(ok, std::string(json ? json : "", json ? len : 0));
            });
        }

        void appendListed(void *listUser, const char *relPath, size_t len) {
            dropExceptions("an asset listing", [&] {
                if (relPath) static_cast<std::vector<std::string> *>(listUser)->emplace_back(relPath, len);
            });
        }
    }

    void CRouterAdapter::onDispatch(std::string_view json) {
        if (router_.dispatch) router_.dispatch(router_.user, json.data(), json.size());
    }

    void CRouterAdapter::onQuery(std::string name, std::string payload, std::function<void(bool, std::string)> done) {
        if (!router_.query) {
            if (done) done(false, "no query handler");

            return;
        }

        auto *token = new QueryDone(std::move(done));
        router_.query(router_.user, name.c_str(), name.size(), payload.c_str(), payload.size(), &completeQuery, token);
    }

    bool CAssetSourceAdapter::read(const std::string &relPath, std::vector<uint8_t> &out) const {
        out.clear();
        if (!source_.read) return false;

        uint8_t *data = nullptr;
        size_t len = 0;
        if (!source_.read(source_.user, relPath.c_str(), &data, &len)) return false;

        if (data && len) out.assign(data, data + len);

        if (source_.free_buffer) source_.free_buffer(source_.user, data, len);

        return !out.empty();
    }

    bool CAssetSourceAdapter::exists(const std::string &relPath) const {
        return source_.exists && source_.exists(source_.user, relPath.c_str());
    }

    bool CAssetSourceAdapter::list(const std::string &relDir, std::vector<std::string> &out) const {
        return source_.list && source_.list(source_.user, relDir.c_str(), &appendListed, &out);
    }
}
