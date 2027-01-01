#include "FileManager.h"
#include <fstream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace storage {
    using core::StorageException;

    static bool reserved(string part) {
        for (char& c : part)
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        return part == ".git" || part == ".mygit";
    }

    static void rejectLinks(const fs::path& path) {
        if (fs::is_symlink(fs::symlink_status(path)))
            throw StorageException("Symbolic link not supported: " + path.u8string());
#ifdef _WIN32
        auto attrs = GetFileAttributesW(path.c_str());
        if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_REPARSE_POINT))
            throw StorageException("Reparse point not supported");
#endif
    }

    FileManager::FileManager(const string& path) try
        : base(fs::weakly_canonical(fs::absolute(fs::u8path(path)))) {
        if (fs::exists(base) && !fs::is_directory(base))
            throw StorageException("Expected a working directory");
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    fs::path FileManager::checked(const string& path) const try {
        auto result = base;
        auto rel = fs::u8path(path);
        if (rel.has_root_path() || path.empty() ||
            path.find_first_of("\\:\r\n") != string::npos || path.find('\0') != string::npos)
            throw StorageException("Invalid relative path: " + path);
        rejectLinks(base);
        for (const auto& part : rel) {
            if (part == "." || part.empty()) continue;
            auto name = part.u8string();
            if (part == ".." || name.back() == ' ' || name.back() == '.')
                throw StorageException("Invalid path component: " + name);
            result /= part;
            rejectLinks(result);
        }
        return result;
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    string FileManager::relative(string p) const try {
        for (char& c : p) if (c == '\\') c = '/';
        auto path = checked(p).lexically_relative(base);
        for (const auto& part : path)
            if (reserved(part.u8string())) throw StorageException("Reserved path");
        return path.generic_u8string();
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    string FileManager::external(const string& p) const try {
        if (p.empty()) throw StorageException("Empty remote path");
        auto remote = fs::weakly_canonical(base / fs::u8path(p));
        for (const auto& part : remote)
            if (reserved(part.u8string())) throw StorageException("Reserved remote path");
        if (remote == base || (fs::exists(remote) && fs::exists(base) && fs::equivalent(base, remote)))
            throw StorageException("Remote must be different from local repository");
        return remote.generic_u8string();
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    bool FileManager::empty() const try {
        return !fs::exists(base) || fs::is_empty(base);
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    bool FileManager::exists(const string& p) const try {
        return fs::exists(checked(p));
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    bool FileManager::regular(const string& p) const try {
        return fs::is_regular_file(checked(p));
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    void FileManager::create(const string& p) try {
        fs::create_directories(checked(p));
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    string FileManager::read(const string& p) const {
        if (!regular(p)) throw StorageException("File not found: " + p);
        std::ifstream in(checked(p), std::ios::binary);
        if (!in) throw StorageException("Cannot read " + p);
        string result;
        char buf[8192];
        while (in.read(buf, sizeof buf) || in.gcount())
            result.append(buf, static_cast<size_t>(in.gcount()));
        if (in.bad()) throw StorageException("Read failed: " + p);
        return result;
    }

    void FileManager::write(const string& p, const string& data) try {
        auto path = checked(p);
        fs::create_directories(path.parent_path());
        if (fs::exists(path) && (!fs::is_regular_file(path) || fs::hard_link_count(path) > 1))
            throw StorageException("Unsafe output: " + p);
        std::ofstream out(path, std::ios::binary);
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        out.close();
        if (!out) throw StorageException("Write failed: " + p);
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    void FileManager::erase(const string& p) try {
        auto path = checked(p);
        if (!fs::is_regular_file(path)) return;
        fs::remove(path);
        auto parent = path.parent_path();
        while (parent != base && parent != base / ".mygit" &&
               parent != base / ".mygit/staging" && fs::is_empty(parent)) {
            fs::remove(parent);
            parent = parent.parent_path();
        }
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }

    core::Paths FileManager::list(const string& p, bool recursive) const try {
        core::Paths result;
        auto dir = checked(p);
        if (fs::is_regular_file(dir)) result.add(p);
        else if (fs::is_directory(dir)) {
            for (const auto& entry : fs::directory_iterator(dir)) {
                auto name = entry.path().filename().u8string();
                if (recursive && reserved(name)) continue;
                rejectLinks(entry.path());
                auto item = entry.path().lexically_relative(base).generic_u8string();
                if (!recursive) result.add(name);
                else if (entry.is_regular_file()) result.add(relative(item));
                else if (entry.is_directory())
                    for (const auto& file : list(item, true)) result.add(file);
            }
        }
        return result;
    } catch (const fs::filesystem_error& e) { throw StorageException(e.what()); }
}
