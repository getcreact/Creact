#ifndef CREACT_TESTS_UNIT_FILE_FIXTURES_H
#define CREACT_TESTS_UNIT_FILE_FIXTURES_H

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace creact::test {
    class TempDir {
    public:
        explicit TempDir(const std::string &tag) {
            static int counter = 0;
            path_ = std::filesystem::temp_directory_path() /
                    ("creact_" + tag + "_" + processToken() + "_" + std::to_string(++counter));
            std::filesystem::remove_all(path_);
            std::filesystem::create_directories(path_);
        }

        ~TempDir() {
            std::error_code ec;
            std::filesystem::remove_all(path_, ec);
        }

        TempDir(const TempDir &) = delete;

        TempDir &operator=(const TempDir &) = delete;

        const std::filesystem::path &path() const { return path_; }

        std::filesystem::path operator/(const std::string &name) const { return path_ / name; }

        std::string file(const std::string &name) const { return (path_ / name).string(); }

    private:
        static const std::string &processToken() {
            static const std::string token = std::to_string(std::random_device{}());

            return token;
        }

        std::filesystem::path path_;
    };

    inline std::string ringFixture(const char *name) {
        return std::string(CREACT_RING_FIXTURES_DIR) + "/" + name;
    }

    inline std::string readFile(const std::string &path) {
        std::ifstream f(path, std::ios::binary);

        return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }

    inline std::string readOnceWritten(const std::filesystem::path &file, const std::string &expected) {
        for (int attempt = 0; attempt < 200 && readFile(file.string()) != expected; ++attempt) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        return readFile(file.string());
    }

    inline void writeFile(const std::filesystem::path &path, const std::string &bytes) {
        std::ofstream f(path, std::ios::binary | std::ios::trunc);
        f.write(bytes.data(), std::streamsize(bytes.size()));
    }

    inline void writeFile(const std::filesystem::path &path, const std::vector<uint8_t> &bytes) {
        writeFile(path, std::string(bytes.begin(), bytes.end()));
    }
}

#endif
