#pragma once
#include "ReadableOwnerThreadTransaction.h"

namespace helen::script {
/** @brief Explicit optional capability for native-owned numeric catalogs; ordinary readable recipes do not implicitly gain it. */
class CatalogOwnerThreadTransaction : public ReadableOwnerThreadTransaction {
public:
    /** @brief Returns immutable catalog authority without touching engine state, for admission before publication. */
    virtual std::size_t CatalogCount() const noexcept = 0;
    /** @brief Captures current finite native facts on the owner thread while idle; unavailable observations must throw. */
    virtual std::vector<double> CaptureCatalog(std::uint32_t catalog) const = 0;
};
}
