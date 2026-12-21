// @public
#pragma once
#include <vector>
#include <string>
#include "Infra/Hash.h"
#include "RSymbol/RNames.h"

namespace Citron {

struct RIdentifier
{
    std::string text;
    bool operator==(const RIdentifier& other) const = default;
};

} // namespace Citron

namespace std {

template<>
struct hash<Citron::RIdentifier>
{
    size_t operator()(const Citron::RIdentifier& identifier) const noexcept
    {
        size_t s = 0;
        Citron::hash_combine(s, identifier.text);
        return s;
    }
};

} // namespace std