#pragma once
#include "OwnerThreadTransaction.h"
#include "X86SessionConfig.h"
#include <optional>
#include <array>

namespace helen::script::tests {
/** @brief Exercises the real session component inside the production sticky phase guard, with deterministic fixture-only cache corruption. */
class SessionConfigTransactionFixture final : public OwnerThreadTransaction {
private:
    /** @brief Required session component owns no fixture resources and outlives this operation. */
    const X86SessionConfig& Session;
    /** @brief Owned fixture cache field permits a post-reload mismatch without touching game state. */
    int& Cached;
    /** @brief Explicit native test target remains within the fixture field's approved domain. */
    const int Selected;
    /** @brief When true, corrupts only the fixture's cache after its real reload. */
    const bool Corrupt;
    /** @brief Absent before preflight; a successful capture supplies every later phase. */
    std::optional<SessionConfigSnapshot> Baseline;
public:
    /** @brief Counts entries into the first mutating phase, exposing forbidden retries. */
    unsigned Stages=0;
    /** @brief Becomes true only after complete selected cache verification. */
    bool Published=false;
    /** @brief Retains explicit test dependencies without file reads or engine entry. */
    SessionConfigTransactionFixture(const X86SessionConfig& session,int& cached,int selected,bool corrupt)
        : Session(session),Cached(cached),Selected(selected),Corrupt(corrupt) {}
    /** @brief Checks the literal fixture request/proposal and captures the real authorized session baseline. */
    void Preflight(const NativeEventPacket& request,std::span<const double> proposal) override {
        if (request.Count!=1 || request.Values()[0]!=Cached || proposal.size()!=1 || proposal[0]!=Selected) {
            throw std::invalid_argument("Session transaction fixture request differs from its native state");
        }
        Baseline.emplace(Session.Capture());
    }
    /** @brief Performs actual stale-byte-checked session staging through the production component. */
    void Stage() override {
        ++Stages;
        const std::array<helen::IniValueEdit,1> edits{helen::IniValueEdit(L"Fixture",L"Value",std::to_wstring(Selected))};
        Session.Stage(Baseline.value(),edits);
    }
    /** @brief Reloads the real redirected fixture file through its fixed ABI, then optionally damages owned cache readback. */
    void Apply() override { Session.Reload(Baseline.value()); if (Corrupt) { Cached=0; } }
    /** @brief Requires the selected value and preserved original/location/cache ownership before publishing. */
    void Verify() override {
        const std::array<IniNumericBinding,1> fields{IniNumericBinding(L"Fixture",L"Value",0,4,IniNumberFormat::Integer)};
        Session.VerifySelected(Baseline.value(),fields,std::array<double,1>{static_cast<double>(Selected)},1);
    }
    /** @brief Only the production guard's final successful phase can expose fixture success. */
    std::vector<double> Publish() override { Published=true; return {static_cast<double>(Cached)}; }
};
}
