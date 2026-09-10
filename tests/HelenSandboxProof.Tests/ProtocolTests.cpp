#include "BridgeCodec.h"
#include "ProofCapabilityService.h"
#include "WorkerSession.h"
#include "WorkerPrivilegePolicy.h"
#include "PipeCompletion.h"
#include "PipeOperationQueue.h"
#include "PipeBackpressureTests.h"
#include "PipeRequestDeadlineTests.h"
#include <windows.h>
#include <iostream>
#include <stdexcept>
#include <algorithm>
/** @brief Converts an incorrect observed behavior into a console-only test failure. */
void Expect(bool condition, const char* message) { if (!condition) { throw std::runtime_error(message); } }
/** @brief Asserts decoder rejection using actual wire input. */
void Reject(std::span<const std::byte> bytes) {
    bool rejected = false;
    try { (void)helen::sandbox::BridgeCodec::Decode(bytes); } catch (const std::invalid_argument&) { rejected = true; }
    Expect(rejected,"Malformed wire accepted");
}
/** @brief Exhausts every single-byte replacement against independently specified valid request fields. */
void ExhaustMutations(const std::vector<std::byte>& literal) {
    for (std::size_t offset=0; offset<literal.size(); ++offset) {
        for (unsigned value=0; value<256; ++value) {
            std::vector<std::byte> changed=literal;
            changed[offset]=static_cast<std::byte>(value);
            const bool identityField=offset>=12 && offset<36;
            const bool zeroRequest=offset==12 && value==0;
            const bool expectedValid=(identityField && !zeroRequest) || changed[offset]==literal[offset];
            bool accepted=false;
            try {
                const helen::sandbox::BridgeMessage decoded=helen::sandbox::BridgeCodec::Decode(changed);
                accepted=true;
                Expect(helen::sandbox::BridgeCodec::Encode(decoded)==changed,"Mutation round trip lost data");
                Expect(helen::sandbox::ProofCapabilityService::Execute(decoded).Value==42,"Valid mutation changed capability result");
            } catch (const std::invalid_argument&) {}
            Expect(accepted==expectedValid,"Single-byte mutation violated literal protocol contract");
        }
    }
    for (std::size_t length=41; length<=4096; ++length) {
        std::vector<std::byte> oversized=literal;
        oversized.resize(length,std::byte{0xa5});
        Reject(oversized);
    }
}
/** @brief Injects a non-completing kernel-status boundary to prove cancellation never waits indefinitely or frees pending storage. */
void CancellationDeadline() {
    using namespace helen::sandbox;
    const std::wstring name=L"\\\\.\\pipe\\HelenHookProof-Cancellation-"+std::to_wstring(GetCurrentProcessId());
    NativeHandle pipe(CreateNamedPipeW(name.c_str(),PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED|FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_MESSAGE|PIPE_READMODE_MESSAGE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,1,256,256,2000,nullptr));
    Expect(pipe.Get()!=INVALID_HANDLE_VALUE,"Cancellation fixture endpoint creation failed");
    auto operation=std::make_unique<PipeOperation>(pipe.Get());
    PipeOperationQueue::Collect();
    // No I/O is actually submitted: this is the exact rare boundary where a kernel
    // status remains pending and cancellation reports ERROR_NOT_FOUND indefinitely.
    operation->State().Internal=0x103;
    const HANDLE completion=operation->CompletionEvent();
    OVERLAPPED* const pending=&operation->State();
    const ULONGLONG started=GetTickCount64();
    bool timedOut=false;
    try { (void)PipeCompletion::Finish(operation,FALSE,ERROR_IO_PENDING); }
    catch (const std::system_error& error) { timedOut=error.code().value()==ERROR_TIMEOUT; }
    Expect(timedOut && GetTickCount64()-started<10000,"Cancellation escaped its complete teardown deadline");
    Expect(!operation,"Incomplete kernel operation was left with the returning caller");
    pending->Internal=0;
    Expect(SetEvent(completion)!=FALSE,"Deferred completion storage was released prematurely");
    PipeOperationQueue::Collect();
    std::vector<std::unique_ptr<PipeOperation>> bounded;
    for (unsigned index=0;index<8;++index) { bounded.push_back(std::make_unique<PipeOperation>(pipe.Get())); }
    bool exhausted=false;
    try { auto ninth=std::make_unique<PipeOperation>(pipe.Get()); } catch (const std::runtime_error&) { exhausted=true; }
    Expect(exhausted,"Unbounded pending pipe operation allocation accepted");
}
/** @brief Exercises literal framing, invalid values and the real read-only capability. */
int main() {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    try {
        using namespace helen::sandbox;
        const LUID traverse{23,0};
        const std::array<LUID_AND_ATTRIBUTES,1> allowed{{{traverse,SE_PRIVILEGE_ENABLED}}};
        WorkerPrivilegePolicy::Require(allowed,traverse);
        for (DWORD attributes : {DWORD{0},DWORD{SE_PRIVILEGE_ENABLED}}) {
            const std::array<LUID_AND_ATTRIBUTES,1> dangerous{{{LUID{20,0},attributes}}};
            bool denied=false;
            try { WorkerPrivilegePolicy::Require(dangerous,traverse); } catch (const std::invalid_argument&) { denied=true; }
            Expect(denied,"Retained dangerous privilege accepted, including disabled privilege");
        }
        const unsigned char literal[40] = {0x31,0x4b,0x48,0x48,1,0,1,0,40,0,0,0,1,0,0,0,0,0,0,0,
            1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,0,0,0,0};
        std::vector<std::byte> wire;
        for (unsigned char value : literal) { wire.push_back(static_cast<std::byte>(value)); }
        ExhaustMutations(wire);
        const BridgeMessage decoded = BridgeCodec::Decode(wire);
        Expect(decoded.Version==1 && decoded.Operation==BridgeOperation::ReadSnapshot && decoded.RequestId==1 && decoded.Value==0,
            "Literal message decoded incorrectly");
        Expect(decoded.SessionId.front()==std::byte{1} && decoded.SessionId.back()==std::byte{16},"Session identity damaged");
        Expect(BridgeCodec::Encode(decoded)==wire,"Literal round trip changed bytes");
        const BridgeMessage reply = ProofCapabilityService::Execute(decoded);
        Expect(reply.Value==42 && reply.Operation==BridgeOperation::Snapshot && reply.RequestId==1 && reply.SessionId==decoded.SessionId,
            "Capability did not return its fixed snapshot");
        for (std::size_t length=0; length<40; ++length) { Reject(std::span(wire).first(length)); }
        auto extra=wire; extra.push_back(std::byte{0}); Reject(extra);
        for (const std::size_t offset : {0,4,6,8,36}) { auto invalid=wire; invalid[offset]=std::byte{0xff}; Reject(invalid); }
        auto largerId=wire; largerId[12]=std::byte{255};
        Expect(BridgeCodec::Decode(largerId).RequestId==255,"Valid nonzero request ID rejected");
        auto zeroId=wire; zeroId[12]=std::byte{0}; Reject(zeroId);
        auto zeroSession=wire; std::fill(zeroSession.begin()+20,zeroSession.begin()+36,std::byte{0}); Reject(zeroSession);
        bool rejected=false;
        try { (void)ProofCapabilityService::Execute(reply); } catch (const std::invalid_argument&) { rejected=true; }
        Expect(rejected,"Response accepted as a command");
        for (const bool decreasing : {false,true}) {
            WorkerSession session(decoded.SessionId);
            BridgeMessage first=decoded; first.RequestId=2;
            Expect(session.Execute(first).Value==42,"Valid session request failed");
            BridgeMessage replay=first; replay.RequestId=decreasing?1:2;
            rejected=false;
            try { (void)session.Execute(replay); } catch (const std::invalid_argument&) { rejected=true; }
            Expect(rejected,"Duplicate or decreasing request dispatched");
            first.RequestId=3; rejected=false;
            try { (void)session.Execute(first); } catch (const std::invalid_argument&) { rejected=true; }
            Expect(rejected,"Rejected session remained usable");
        }
        WorkerSession mismatch(decoded.SessionId);
        BridgeMessage wrong=decoded; wrong.SessionId[0]=std::byte{99}; rejected=false;
        try { (void)mismatch.Execute(wrong); } catch (const std::invalid_argument&) { rejected=true; }
        Expect(rejected,"Wrong session dispatched");
        WorkerSession ordered(decoded.SessionId);
        Expect(ordered.Execute(decoded).Value==42,"First request failed");
        BridgeMessage next=decoded; next.RequestId=2;
        Expect(ordered.Execute(next).RequestId==2,"Increasing request failed");
        rejected=false;
        try { WorkerSession invalid(std::array<std::byte,16>{}); } catch (const std::invalid_argument&) { rejected=true; }
        Expect(rejected,"Empty session identity accepted");
        CancellationDeadline();
        tests::PipeBackpressureTests::Run();
        tests::PipeRequestDeadlineTests::Run();
        std::cout << "{\"suite\":\"Protocol\",\"outcome\":\"Pass\"}\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
