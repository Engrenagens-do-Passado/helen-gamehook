#pragma once
#include "OwnerThreadProposalTarget.h"
#include "VerifiedOwnerOperation.h"
#include "ReadableOwnerThreadTransaction.h"
#include "CatalogOwnerThreadTransaction.h"
#include <map>
#include <memory>
#include <string>

namespace helen::script {
class OwnerThreadMessage;
/** @brief Native-created own-pack recipe registration with owned transaction, verification guard and bounded handoff. */
class ApprovedOwnerTransaction final : public LiveProposalTarget {
private:
    /** @brief Source mailbox outlives this registration and joined supervisor shutdown. */
    NativeEventMailbox& Source;
    /** @brief Sole ownership prevents the native transaction being destroyed or replaced during execution. */
    const std::unique_ptr<OwnerThreadTransaction> Transaction;
    /** @brief Optional typed alias into Transaction, established only by CreateReadable before publication; null means no read capability. */
    const ReadableOwnerThreadTransaction* Reader=nullptr;
    /** @brief Optional typed alias into the owned transaction, set only by explicit catalog-readable construction. */
    const CatalogOwnerThreadTransaction* CatalogReader=nullptr;
    /** @brief Successfully captured finite numeric snapshots; absent entries are uncaptured, not successful empty catalogs. */
    std::map<std::uint32_t,std::vector<double>> Catalogs;
    /** @brief Source context owning all retained catalog snapshots; generation replacement makes old values unreadable. */
    std::uint64_t CatalogGeneration;
    /** @brief Native creator exclusively owns immediate read access and mutation status inspection. */
    const DWORD Owner=GetCurrentThreadId();
    /** @brief Retains the mutation uncertainty lock for the entire admitted recipe lifetime. */
    VerifiedOwnerOperation Operation;
    /** @brief Owns copied request/proposal storage and synchronization until the supervisor has stopped. */
    OwnerThreadHandoff Handoff;
    /** @brief Supervisor adapter borrows Source and Handoff, both retained throughout its lifetime. */
    OwnerThreadProposalTarget Adapter;
    /** @brief Optional explicit native message dispatcher is destroyed before its required handoff and guarded transaction. */
    std::unique_ptr<OwnerThreadMessage> Dispatcher;
public:
    /** @brief Exact native-approved pack identity, never selected by worker output. */
    const std::string PackId;
    /** @brief Exact executable-build identity matched during own-pack admission. */
    const std::string BuildId;
    /** @brief Unique recipe name matched to one independently approved live event. */
    const std::string Recipe;
    /** @brief Takes an existing trusted implementation; no native code is compiled or selected from script data. */
    ApprovedOwnerTransaction(std::string packId, std::string buildId, std::string recipe,
        NativeEventMailbox& source, std::unique_ptr<OwnerThreadTransaction> transaction);
    /** @brief Destroys native dispatch storage on its owner only after external supervision has joined. */
    ~ApprovedOwnerTransaction() override;
    /** @brief Transfers a typed readable implementation and binds its read alias without casts or separate borrowed lifetime. */
    static std::unique_ptr<ApprovedOwnerTransaction> CreateReadable(std::string packId,std::string buildId,std::string recipe,
        NativeEventMailbox& source,std::unique_ptr<ReadableOwnerThreadTransaction> transaction);
    /** @brief Transfers sole ownership of a catalog-capable recipe and publishes its typed scalar/catalog aliases together. */
    static std::unique_ptr<ApprovedOwnerTransaction> CreateCatalogReadable(std::string packId,std::string buildId,std::string recipe,
        NativeEventMailbox& source,std::unique_ptr<CatalogOwnerThreadTransaction> transaction);
    /** @brief Checks immutable catalog authority without observing native state; at most 64 identifiers are allowed. */
    void RequireCatalog(std::uint32_t catalog) const;
    /** @brief Replaces one snapshot only after validating all values; failed capture removes its old snapshot. */
    std::size_t CaptureCatalog(std::uint32_t catalog);
    /** @brief Reads one bounded captured value without recapturing native state; only the owner may read while unlocked. */
    double ReadCatalogValue(std::uint32_t catalog,std::uint32_t index) const;
    /** @brief Validates read capability and fixed field bounds without touching game state, before menu publication. */
    void RequireReadField(std::uint32_t field) const;
    /** @brief Returns one fresh finite field on the owner thread while mutation integrity is known, without requiring unrelated observations. */
    double ReadField(std::uint32_t field) const;
    /** @brief Installs one private owner-message boundary before worker startup; manual hosts may deliberately omit this binding. */
    void EnableMessageDispatch();
    /** @brief Pins the same live worker lifetime used by the serial supervisor before accepting requests. */
    void BindWorkerLifetime(HANDLE workerExit) override;
    /** @brief Captures immutable native request identity on the supervisor thread. */
    void Begin(const NativeEventPacket& request) override;
    /** @brief Queues a matched proposal and waits only on the supervisor; successful return requires verified owner completion. */
    std::optional<NativeEventPacket> Apply(const NativeEventPacket& request, std::span<const double> values) override;
    /** @brief Drops only uncoupled pre-dispatch captures; native running work is never forcibly rolled back. */
    void Cancel() noexcept override;
    /** @brief Executes at most one current source-generation request at the construction-thread boundary, without worker waits. */
    bool Pump();
    /** @brief Borrows a native scheduling hint; runtime callbacks must not wait on it. */
    HANDLE RequestEvent() const noexcept;
    /** @brief Checks exact borrowed source identity before a prepared session accepts this native registration. */
    bool UsesSource(const NativeEventMailbox& source) const noexcept;
private:
    /** @brief Rejects absent required native ownership before the verification wrapper is constructed. */
    static OwnerThreadTransaction& RequireTransaction(const std::unique_ptr<OwnerThreadTransaction>& transaction);
    /** @brief Enforces bounded identifier spelling consistently with live profile names. */
    static std::string RequireIdentifier(std::string value);
};
}
