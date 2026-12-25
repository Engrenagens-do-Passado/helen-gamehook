#pragma once
#include "X86RefreshDefinition.h"
#include <HelenHook/BuildMatchDefinition.h>

namespace helen::script {
/** @brief Retains one exact-build refresh requirement independently of construction-only route resolvers and recipe input files. */
class X86RefreshStartupPlan final {
public:
    /** @brief Required immutable executable identity is revalidated against the process at the installation boundary. */
    const BuildMatchDefinition Match;
    /** @brief Owned exact-byte refresh descriptor cannot be replaced by later file edits or worker output. */
    const X86RefreshDefinition Definition;
    /** @brief Validates and copies explicit startup metadata without resolving native addresses or installing a patch. */
    X86RefreshStartupPlan(const BuildMatchDefinition& match,const X86RefreshDefinition& definition);
    /** @brief Installs only during trusted executable-entry initialization after enclosing hook-conflict admission; never starts a transaction. */
    void Install() const;
};
}
