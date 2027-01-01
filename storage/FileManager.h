#pragma once
#include "../core/IStorage.h"
#include <filesystem>

namespace storage {
    using core::string;
    namespace fs = std::filesystem;

    class FileManager {
        fs::path base;
        fs::path checked(const string& path) const;
    public:
        explicit FileManager(const string& path);
        string root() const { return base.generic_u8string(); }
        string relative(string p) const;
        string external(const string& p) const;
        bool exists(const string& p) const;
        bool empty() const;
        bool regular(const string& p) const;
        void create(const string& p);
        string read(const string& p) const;
        void write(const string& p, const string& data);
        void erase(const string& p);
        core::Paths list(const string& p, bool recursive = false) const;
    };
}
