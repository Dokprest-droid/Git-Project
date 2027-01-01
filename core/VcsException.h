#pragma once
#include <stdexcept>
#include <string>

namespace core {
    class VcsException : public std::runtime_error {
    public:
        using std::runtime_error::runtime_error;
    };

    class IndexException : public VcsException {
    public:
        using VcsException::VcsException;
    };

    class StorageException : public VcsException {
    public:
        using VcsException::VcsException;
    };

    inline void require(bool condition, const std::string& message) {
        if (!condition)
            throw VcsException(message);
    }
}
