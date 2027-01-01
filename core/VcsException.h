#pragma once
#include <stdexcept>
namespace core {
class VcsException : public std::runtime_error { public: using std::runtime_error::runtime_error; };
class IndexException : public VcsException { public: using VcsException::VcsException; };
}
