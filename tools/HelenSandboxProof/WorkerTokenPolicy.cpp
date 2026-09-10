#include "WorkerTokenPolicy.h"
#include "WorkerPrivilegePolicy.h"
#include "NativeHandle.h"
#include "NativeTokenAttributes.h"
#include <cstring>
#include <cstdint>
#include <array>
#include <stdexcept>
#include <system_error>
#include <vector>
#include <string>
/** @brief Native read-only token attribute query; ABI documented by System Informer's phnt/ntseapi.h. */
extern "C" NTSYSAPI NTSTATUS NTAPI NtQuerySecurityAttributesToken(
    HANDLE token, PCUNICODE_STRING names, ULONG count, PVOID buffer, ULONG length, PULONG returned);
#pragma comment(lib, "ntdll.lib")
namespace {
    /** @brief Rejects pointers outside the native result before any record or value is copied. */
    void RequireRange(const unsigned char* buffer, size_t length, const void* pointer, size_t bytes) {
        const uintptr_t start=reinterpret_cast<uintptr_t>(buffer);
        const uintptr_t address=reinterpret_cast<uintptr_t>(pointer);
        if (address<start || address-start>length || bytes>length-(address-start)) {
            throw std::invalid_argument("Native token attribute points outside its result");
        }
    }
    /** @brief Requires the kernel's single enabled LPAC marker; unsupported queries always fail closed. */
    void RequireLpacAttribute(HANDLE token) {
        wchar_t name[]=L"WIN://NOALLAPPPKG";
        UNICODE_STRING requested{sizeof(name)-sizeof(wchar_t),sizeof(name),name};
        std::array<unsigned char,65536> buffer{};
        ULONG returned=0;
        const NTSTATUS status=NtQuerySecurityAttributesToken(token,&requested,1,buffer.data(),static_cast<ULONG>(buffer.size()),&returned);
        if (status!=0) { throw std::runtime_error("Native LPAC attribute query failed: NTSTATUS "+std::to_string(static_cast<ULONG>(status))); }
        if (returned<sizeof(helen::sandbox::NativeTokenAttributes) || returned>buffer.size()) { throw std::invalid_argument("Invalid native token attribute length"); }
        helen::sandbox::NativeTokenAttributes header;
        std::memcpy(&header,buffer.data(),sizeof(header));
        if (header.Version!=1 || header.Reserved!=0 || header.AttributeCount!=1) { throw std::invalid_argument("Missing or ambiguous LPAC attribute"); }
        RequireRange(buffer.data(),returned,header.Attributes,sizeof(helen::sandbox::NativeTokenAttribute));
        helen::sandbox::NativeTokenAttribute attribute;
        std::memcpy(&attribute,header.Attributes,sizeof(attribute));
        if (attribute.Name.Length!=requested.Length || attribute.Name.MaximumLength<attribute.Name.Length ||
            attribute.ValueType!=2 || attribute.Reserved!=0 || attribute.Flags!=0 || attribute.ValueCount!=1) {
            throw std::invalid_argument("Unexpected LPAC attribute shape or flags");
        }
        RequireRange(buffer.data(),returned,attribute.Name.Buffer,attribute.Name.Length);
        if (std::memcmp(attribute.Name.Buffer,name,requested.Length)!=0) { throw std::invalid_argument("LPAC attribute name mismatch"); }
        RequireRange(buffer.data(),returned,attribute.Values,sizeof(ULONGLONG));
        ULONGLONG value;
        std::memcpy(&value,attribute.Values,sizeof(value));
        if (value!=1) { throw std::invalid_argument("LPAC attribute is not enabled"); }
    }
    /** @brief Queries a token buffer using the required size; errors never become default values. */
    std::vector<unsigned char> Query(HANDLE token, TOKEN_INFORMATION_CLASS kind) {
        DWORD size=0;
        GetTokenInformation(token,kind,nullptr,0,&size);
        if (GetLastError()!=ERROR_INSUFFICIENT_BUFFER || size==0) { throw std::system_error(GetLastError(),std::system_category(),"Token size"); }
        std::vector<unsigned char> bytes(size);
        if (!GetTokenInformation(token,kind,bytes.data(),size,&size)) { throw std::system_error(GetLastError(),std::system_category(),"Token query"); }
        return bytes;
    }
    /** @brief Opens only token-query access and transfers ownership to an RAII handle. */
    helen::sandbox::NativeHandle Open(HANDLE process) {
        HANDLE token=nullptr;
        if (!OpenProcessToken(process,TOKEN_QUERY,&token)) { throw std::system_error(GetLastError(),std::system_category(),"OpenProcessToken"); }
        return helen::sandbox::NativeHandle(token);
    }
    /** @brief Copies a scalar token property, rejecting unexpected query sizes. */
    DWORD Scalar(HANDLE token,TOKEN_INFORMATION_CLASS kind) {
        DWORD value=0;
        DWORD size=0;
        if (!GetTokenInformation(token,kind,&value,sizeof(value),&size)) { throw std::system_error(GetLastError(),std::system_category(),"Scalar token query class "+std::to_string(kind)); }
        if (size!=sizeof(value)) { throw std::runtime_error("Unexpected scalar token size"); }
        return value;
    }
}
namespace helen::sandbox {
    void WorkerTokenPolicy::RequireRestrictedSelf() {
        const NativeHandle token=Open(GetCurrentProcess());
        if (Scalar(token.Get(),TokenIsAppContainer)!=1) { throw std::invalid_argument("Source client requires an LPAC worker"); }
        const auto identity=Query(token.Get(),TokenAppContainerSid);
        if (identity.size()<sizeof(TOKEN_APPCONTAINER_INFORMATION)) { throw std::invalid_argument("Truncated self container identity"); }
        TOKEN_APPCONTAINER_INFORMATION information;
        std::memcpy(&information,identity.data(),sizeof(information));
        RequireRange(identity.data(),identity.size(),information.TokenAppContainer,8);
        if (!IsValidSid(information.TokenAppContainer)) { throw std::invalid_argument("Invalid self container SID"); }
        RequireRange(identity.data(),identity.size(),information.TokenAppContainer,GetLengthSid(information.TokenAppContainer));
        RequireRestrictedWithKnownPrivileges(GetCurrentProcess(),information.TokenAppContainer);
    }
    void WorkerTokenPolicy::RemoveUnexpectedPrivileges(HANDLE process) {
        HANDLE raw=nullptr;
        if (!OpenProcessToken(process,TOKEN_QUERY|TOKEN_ADJUST_PRIVILEGES,&raw)) { throw std::system_error(GetLastError(),std::system_category(),"Open worker privilege initialization token"); }
        const NativeHandle token(raw);
        const auto bytes=Query(token.Get(),TokenPrivileges);
        const auto* privileges=reinterpret_cast<const TOKEN_PRIVILEGES*>(bytes.data());
        LUID traverse;
        if (!LookupPrivilegeValueW(nullptr,SE_CHANGE_NOTIFY_NAME,&traverse)) { throw std::system_error(GetLastError(),std::system_category(),"Resolve worker privilege allowlist"); }
        for (DWORD index=0;index<privileges->PrivilegeCount;++index) {
            const LUID luid=privileges->Privileges[index].Luid;
            if (luid.LowPart==traverse.LowPart && luid.HighPart==traverse.HighPart) { continue; }
            TOKEN_PRIVILEGES removal{};
            removal.PrivilegeCount=1;
            removal.Privileges[0]={luid,SE_PRIVILEGE_REMOVED};
            SetLastError(ERROR_SUCCESS);
            if (!AdjustTokenPrivileges(token.Get(),FALSE,&removal,0,nullptr,nullptr) || GetLastError()!=ERROR_SUCCESS) {
                throw std::system_error(GetLastError(),std::system_category(),"Remove retained worker privilege");
            }
        }
    }
    void WorkerTokenPolicy::RequireUnelevatedHost() {
        const NativeHandle token=Open(GetCurrentProcess());
        RequireUnelevatedToken(token.Get());
    }
    void WorkerTokenPolicy::RequireUnelevatedToken(HANDLE token) {
        const auto integrity=Query(token,TokenIntegrityLevel);
        const PSID sid=reinterpret_cast<const TOKEN_MANDATORY_LABEL*>(integrity.data())->Label.Sid;
        const DWORD level=*GetSidSubAuthority(sid,*GetSidSubAuthorityCount(sid)-1);
        if (Scalar(token,TokenElevation)!=0 || level>=SECURITY_MANDATORY_HIGH_RID) { throw std::invalid_argument("Elevated hosts are not supported"); }
    }
    void WorkerTokenPolicy::RequireRestricted(HANDLE process, PSID expected) {
        LUID traverse;
        if (!LookupPrivilegeValueW(nullptr,SE_CHANGE_NOTIFY_NAME,&traverse)) { throw std::system_error(GetLastError(),std::system_category(),"Privilege lookup"); }
        if (traverse.LowPart!=TraversalPrivilege.LowPart || traverse.HighPart!=TraversalPrivilege.HighPart) {
            throw std::runtime_error("Windows traversal privilege differs from the supported NT ABI");
        }
        RequireRestrictedWithKnownPrivileges(process,expected);
    }
    void WorkerTokenPolicy::RequireRestrictedWithKnownPrivileges(HANDLE process, PSID expected) {
        const NativeHandle token=Open(process);
        if (Scalar(token.Get(),TokenIsAppContainer)!=1 || Scalar(token.Get(),TokenElevation)!=0) {
            throw std::invalid_argument("Worker is not an unelevated LPAC");
        }
        RequireLpacAttribute(token.Get());
        const auto identity=Query(token.Get(),TokenAppContainerSid);
        const PSID actual=reinterpret_cast<const TOKEN_APPCONTAINER_INFORMATION*>(identity.data())->TokenAppContainer;
        if (!expected || !IsValidSid(expected) || !actual || !EqualSid(actual,expected)) { throw std::invalid_argument("Worker container identity mismatch"); }
        const auto integrity=Query(token.Get(),TokenIntegrityLevel);
        const PSID sid=reinterpret_cast<const TOKEN_MANDATORY_LABEL*>(integrity.data())->Label.Sid;
        const DWORD level=*GetSidSubAuthority(sid,*GetSidSubAuthorityCount(sid)-1);
        if (level!=SECURITY_MANDATORY_LOW_RID) { throw std::invalid_argument("Worker integrity must be low"); }
        const auto capabilities=Query(token.Get(),TokenCapabilities);
        if (reinterpret_cast<const TOKEN_GROUPS*>(capabilities.data())->GroupCount!=0) { throw std::invalid_argument("Worker has undeclared capabilities"); }
        const auto privileges=Query(token.Get(),TokenPrivileges);
        const auto* list=reinterpret_cast<const TOKEN_PRIVILEGES*>(privileges.data());
        WorkerPrivilegePolicy::Require(std::span(list->Privileges,list->PrivilegeCount),TraversalPrivilege);
        const auto groups=Query(token.Get(),TokenGroups);
        const auto* groupList=reinterpret_cast<const TOKEN_GROUPS*>(groups.data());
        for (DWORD index=0; index<groupList->GroupCount; ++index) {
            const auto& group=groupList->Groups[index];
            if ((group.Attributes&SE_GROUP_ENABLED)!=0 && (group.Attributes&SE_GROUP_USE_FOR_DENY_ONLY)==0 &&
                (IsWellKnownSid(group.Sid,WinBuiltinAdministratorsSid) || IsWellKnownSid(group.Sid,WinLocalSystemSid))) {
                throw std::invalid_argument("Worker has an enabled administrative identity");
            }
        }
    }
}
