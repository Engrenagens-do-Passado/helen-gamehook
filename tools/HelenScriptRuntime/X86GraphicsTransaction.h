#pragma once
#include "OwnerThreadTransaction.h"
#include "GraphicsTransactionState.h"
#include "GraphicsTransactionPolicy.h"
#include "X86GraphicsCapture.h"
#include "X86SessionPayloadApply.h"
#include "X86DisplayApplication.h"
#include "FullStateIniProposal.h"
#include "NumericStateCodec.h"
#include <thread>

namespace helen::script {
/** @brief Complete native owner transaction for session graphics; always execute through VerifiedOwnerOperation to retain sticky mutation failures. */
class X86GraphicsTransaction final : public OwnerThreadTransaction {
private:
    /** @brief Explicit phase distinguishes completed steps from in-flight or failed mutation; no phase is retried automatically. */
    enum class Step { Idle, Prepared, Staging, Staged, Applying, Applied, Verifying, Verified, Publishing };
    /** @brief Construction thread exclusively owns mutable transaction state and publication access. */
    const std::thread::id Owner;
    /** @brief Required complete native observation service. */
    const X86GraphicsCapture& Capture;
    /** @brief Required identity-bound session staging and original-file guard. */
    const X86SessionConfig& Session;
    /** @brief Required reload/scalar/no-save Apply/flush/readback sequence. */
    const X86SessionPayloadApply& Settings;
    /** @brief Required single display operation and actual readback. */
    const X86DisplayApplication& Display;
    /** @brief Required initial rendering barrier before baseline capture. */
    const X86RenderingFlush& Rendering;
    /** @brief Required complete settings source/layout used for the selected copy. */
    const MainImagePayloadBinding& Payload;
    /** @brief Required pack-owned conversion between native and menu values. */
    const NumericStateCodec& Codec;
    /** @brief Required immutable event/field/mask roles approved by the native factory. */
    const GraphicsTransactionPolicy& Policy;
    /** @brief Full request/proposal validator shares exactly the policy's native field grant. */
    const FullStateIniProposal Validator;
    /** @brief Only successful publication returns the transaction to Idle. */
    Step Phase=Step::Idle;
    /** @brief Absent before preflight; failure retains captured state and cannot masquerade as Idle. */
    std::optional<GraphicsTransactionState> State;
    /** @brief Last verified menu baseline plus auxiliary state; failed operations never overwrite it. */
    std::optional<NativeEventPacket> LastPublication;
public:
    /** @brief Retains required native services without engine access; all dependencies must outlive execution and publication consumption. */
    X86GraphicsTransaction(const X86GraphicsCapture& capture,const X86SessionConfig& session,const X86SessionPayloadApply& settings,
        const X86DisplayApplication& display,const X86RenderingFlush& rendering,const MainImagePayloadBinding& payload,
        const NumericStateCodec& codec,const GraphicsTransactionPolicy& policy);
    /** @brief Captures after a rendering barrier and validates complete request, selected copy, cache guards and target capabilities before staging. */
    void Preflight(const NativeEventPacket& request,std::span<const double> proposal) override;
    /** @brief Rechecks native readiness then stages the fixed-key edits against the retained session baseline. */
    void Stage() override;
    /** @brief Runs verified settings application followed by at most one explicit display operation; neither publishes success. */
    void Apply() override;
    /** @brief Rechecks settings/cache/mirrors and retained identities after display, captures actual final state and requires exact requested menu/auxiliary values. */
    void Verify() override;
    /** @brief Atomically replaces the owned verified publication only after complete verification and releases preflight state. */
    std::vector<double> Publish() override;
    /** @brief Returns the last successful original event identity with normalized direct fields and actual auxiliary value; absence is an error. */
    const NativeEventPacket& PublishedState() const;
    /** @brief Captures current normalized menu/auxiliary values only while idle, with no worker, rendering flush, or file access; failures never return defaults. */
    std::vector<double> ReadState() const;
    /** @brief Reads one current normalized field while idle, isolating unrelated source failures and preserving all mutation checks. */
    double ReadField(std::uint32_t field) const;
    /** @brief Captures only while idle: zero supplies supported fullscreen pairs, one supplies game-window work area and current display facts. */
    std::vector<double> CaptureCatalog(std::uint32_t catalog) const;
private:
    /** @brief Enforces owner-thread access before reading mutable state and refuses skipped/repeated/failed phases. */
    void RequirePhase(Step phase) const;
};
}
