#include "ApprovedOwnerTransaction.h"
#include "OwnerThreadMessage.h"
#include <stdexcept>
#include <utility>
#include <cmath>

namespace helen::script {
ApprovedOwnerTransaction::ApprovedOwnerTransaction(std::string packId, std::string buildId, std::string recipe,
    NativeEventMailbox& source, std::unique_ptr<OwnerThreadTransaction> transaction)
    : Source(source), Transaction(std::move(transaction)), CatalogGeneration(source.Generation()), Operation(RequireTransaction(Transaction)), Adapter(Source, Handoff),
      PackId(RequireIdentifier(std::move(packId))), BuildId(RequireIdentifier(std::move(buildId))), Recipe(RequireIdentifier(std::move(recipe))) {}
ApprovedOwnerTransaction::~ApprovedOwnerTransaction() = default;
std::unique_ptr<ApprovedOwnerTransaction> ApprovedOwnerTransaction::CreateReadable(std::string packId,std::string buildId,std::string recipe,
    NativeEventMailbox& source,std::unique_ptr<ReadableOwnerThreadTransaction> transaction) {
    const auto* reader=transaction.get();
    auto result=std::make_unique<ApprovedOwnerTransaction>(std::move(packId),std::move(buildId),std::move(recipe),source,std::move(transaction));
    result->Reader=reader;
    return result;
}
void ApprovedOwnerTransaction::RequireReadField(std::uint32_t field) const {
    if (!Reader || Reader->StateValueCount()==0 || Reader->StateValueCount()>64 || field>=Reader->StateValueCount()) {
        throw std::invalid_argument("Owner recipe does not approve the requested native read field");
    }
}
std::unique_ptr<ApprovedOwnerTransaction> ApprovedOwnerTransaction::CreateCatalogReadable(std::string packId,std::string buildId,std::string recipe,
    NativeEventMailbox& source,std::unique_ptr<CatalogOwnerThreadTransaction> transaction) {
    const CatalogOwnerThreadTransaction* reader=transaction.get();
    auto result=CreateReadable(std::move(packId),std::move(buildId),std::move(recipe),source,std::move(transaction));
    result->CatalogReader=reader;
    return result;
}
void ApprovedOwnerTransaction::RequireCatalog(std::uint32_t catalog) const {
    if (!CatalogReader || CatalogReader->CatalogCount()==0 || CatalogReader->CatalogCount()>64 || catalog>=CatalogReader->CatalogCount()) {
        throw std::invalid_argument("Owner recipe does not approve the requested native catalog");
    }
}
std::size_t ApprovedOwnerTransaction::CaptureCatalog(std::uint32_t catalog) {
    if (GetCurrentThreadId()!=Owner) { throw std::logic_error("Native catalog capture requires its owner thread"); }
    RequireCatalog(catalog);
    if (Source.IsClosed()) { throw std::logic_error("Native catalog source is closed"); }
    if (Operation.IsLocked()) { throw std::logic_error("Native catalog capture is locked after uncertain mutation"); }
    const std::uint64_t generation=Source.Generation();
    if (CatalogGeneration!=generation) {
        Catalogs.clear();
        CatalogGeneration=generation;
    }
    Catalogs.erase(catalog);
    std::vector<double> values=CatalogReader->CaptureCatalog(catalog);
    if (Source.IsClosed() || Source.Generation()!=generation) { throw std::logic_error("Native catalog context changed during capture"); }
    if (values.size()>131072) { throw std::runtime_error("Native catalog exceeds its numeric value bound"); }
    for (double value : values) {
        if (!std::isfinite(value)) { throw std::runtime_error("Native catalog returned a nonfinite value"); }
    }
    const std::size_t count=values.size();
    Catalogs.emplace(catalog,std::move(values));
    return count;
}
double ApprovedOwnerTransaction::ReadCatalogValue(std::uint32_t catalog,std::uint32_t index) const {
    if (GetCurrentThreadId()!=Owner) { throw std::logic_error("Native catalog read requires its owner thread"); }
    RequireCatalog(catalog);
    if (Source.IsClosed() || CatalogGeneration!=Source.Generation()) { throw std::logic_error("Native catalog belongs to a revoked context"); }
    if (Operation.IsLocked()) { throw std::logic_error("Native catalog read is locked after uncertain mutation"); }
    const auto found=Catalogs.find(catalog);
    if (found==Catalogs.end() || index>=found->second.size()) { throw std::out_of_range("Native catalog value is not captured"); }
    return found->second[index];
}
double ApprovedOwnerTransaction::ReadField(std::uint32_t field) const {
    if (GetCurrentThreadId()!=Owner) { throw std::logic_error("Native recipe read requires its owner thread"); }
    RequireReadField(field);
    if (Operation.IsLocked()) { throw std::logic_error("Native recipe read is locked after uncertain mutation"); }
    const double value=Reader->ReadField(field);
    if (!std::isfinite(value)) { throw std::runtime_error("Native recipe read returned a nonfinite value"); }
    return value;
}
void ApprovedOwnerTransaction::EnableMessageDispatch() {
    if (Dispatcher) { throw std::logic_error("Owner message dispatch is already enabled"); }
    Dispatcher=std::make_unique<OwnerThreadMessage>(Source,Handoff,Operation);
}
void ApprovedOwnerTransaction::BindWorkerLifetime(HANDLE workerExit) { Adapter.BindWorkerLifetime(workerExit); }
void ApprovedOwnerTransaction::Begin(const NativeEventPacket& request) { Adapter.Begin(request); }
std::optional<NativeEventPacket> ApprovedOwnerTransaction::Apply(const NativeEventPacket& request, std::span<const double> values) { return Adapter.Apply(request, values); }
void ApprovedOwnerTransaction::Cancel() noexcept { Adapter.Cancel(); }
bool ApprovedOwnerTransaction::Pump() {
    if (Source.IsClosed()) { Handoff.Close(); }
    return Handoff.Pump(Source.Generation(), Operation);
}
HANDLE ApprovedOwnerTransaction::RequestEvent() const noexcept { return Handoff.RequestEvent(); }
bool ApprovedOwnerTransaction::UsesSource(const NativeEventMailbox& source) const noexcept { return &Source == &source; }
OwnerThreadTransaction& ApprovedOwnerTransaction::RequireTransaction(const std::unique_ptr<OwnerThreadTransaction>& transaction) {
    if (!transaction) { throw std::invalid_argument("Approved owner transaction requires a native implementation"); }
    return *transaction;
}
std::string ApprovedOwnerTransaction::RequireIdentifier(std::string value) {
    if (value.empty() || value.size() > 128 || value.front() == '.' || value.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") != std::string::npos) {
        throw std::invalid_argument("Approved owner transaction identity is invalid");
    }
    return value;
}
}
