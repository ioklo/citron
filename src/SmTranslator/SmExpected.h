#pragma once
#include <expected>
#include <memory>

namespace Citron {

using DiagPtr = std::shared_ptr<struct Diag>;

template<typename T>
using SmExpected = std::expected<T, DiagPtr>;

} // namespace Citron
