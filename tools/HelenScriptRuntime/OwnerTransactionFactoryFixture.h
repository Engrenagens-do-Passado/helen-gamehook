#pragma once
#include "OwnerTransactionFactory.h"
#include "OwnerTransactionFixture.h"
#include "CatalogTransactionFixture.h"
#include <HelenHook/LoadedBuildPack.h>

namespace helen::script::tests {
/** @brief Test-only native recipe constructor; owns no game resources and never supplies a runtime fallback. */
class OwnerTransactionFactoryFixture final : public OwnerTransactionFactory {
public:
    /** @brief Counts construction calls to prove foreign profile ownership rejects before entering native preparation. */
    unsigned Calls = 0;
    /** @brief Explicit negative-test mode returns a registration tied to another source mailbox. */
    bool ForeignSource = false;
    /** @brief Explicit fixture opt-in exercises native posted-message scheduling instead of requiring a manual owner pump. */
    bool MessageDispatch = false;
    /** @brief Owns the deliberately wrong source only in the foreign-source admission fixture. */
    std::unique_ptr<NativeEventMailbox> Alternate;
    /** @brief Borrows fixture state only while the prepared session retains its registered transaction. */
    std::optional<std::reference_wrapper<OwnerTransactionFixture>> Observed;
    /** @brief Borrows the exact native request event for deterministic fixture scheduling, never production callback waiting. */
    std::optional<HANDLE> Requested;
    /** @brief Admits only the fixture pack/build/recipe and transfers transaction ownership to the prepared session. */
    std::unique_ptr<ApprovedOwnerTransaction> Create(const LoadedBuildPack& pack, const LiveOwnerGrant& grant,
        NativeEventMailbox& mailbox) override {
        ++Calls;
        if (pack.Pack.Id != "neutral-live" || pack.Build.Id != "retail" || grant.Recipe != "fixture.apply") {
            throw std::invalid_argument("Fixture factory refuses an unapproved recipe");
        }
        auto transaction = std::make_unique<CatalogTransactionFixture>();
        Observed = std::ref(transaction->State);
        if (ForeignSource) { Alternate = std::make_unique<NativeEventMailbox>(); }
        auto registration = ApprovedOwnerTransaction::CreateCatalogReadable(pack.Pack.Id, pack.Build.Id, grant.Recipe,
            ForeignSource ? *Alternate : mailbox, std::move(transaction));
        Requested = registration->RequestEvent();
        if (MessageDispatch) { registration->EnableMessageDispatch(); }
        return registration;
    }
};
}
