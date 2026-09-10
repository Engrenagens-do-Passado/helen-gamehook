#include "ScopedFileGrant.h"
#include "NativeHandle.h"
#include <aclapi.h>
#include <system_error>
#include <iostream>
namespace {
    /** @brief Pins each ordinary ancestor before opening its child; no directory ACLs are modified. */
    std::vector<helen::sandbox::NativeHandle> PinDirectories(const std::filesystem::path& path) {
        if (!path.is_absolute() || path!=path.lexically_normal() || path.root_name().wstring().size()!=2) { throw std::invalid_argument("Fixture path must be an absolute normalized drive path"); }
        std::vector<helen::sandbox::NativeHandle> handles;
        std::filesystem::path current=path.root_path();
        std::vector<std::filesystem::path> ancestors{current};
        for (const auto& component:path.parent_path().relative_path()) { current/=component; ancestors.push_back(current); }
        for (const auto& directory:ancestors) {
            helen::sandbox::NativeHandle handle(CreateFileW(directory.c_str(),FILE_LIST_DIRECTORY|FILE_READ_ATTRIBUTES,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
            BY_HANDLE_FILE_INFORMATION info{};
            if (handle.Get()==INVALID_HANDLE_VALUE || !GetFileInformationByHandle(handle.Get(),&info)) { throw std::system_error(GetLastError(),std::system_category(),"Pin fixture ancestor"); }
            if ((info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)!=0 || (info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)==0) { throw std::invalid_argument("Fixture ancestor must be an ordinary directory"); }
            handles.push_back(std::move(handle));
        }
        return handles;
    }
}
namespace helen::sandbox {
    ScopedFileGrant::ScopedFileGrant(const std::filesystem::path& path,PSID sid) : Path(path),Directories(PinDirectories(path)),
        File(CreateFileW(Path.c_str(),READ_CONTROL|WRITE_DAC|FILE_READ_DATA|FILE_READ_ATTRIBUTES,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr)),Original(nullptr),Protection(0),Restored(false) {
        BY_HANDLE_FILE_INFORMATION info;
        if (File.Get()==INVALID_HANDLE_VALUE || !GetFileInformationByHandle(File.Get(),&info)) { throw std::system_error(GetLastError(),std::system_category(),"Inspect fixture image"); }
        if ((info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)!=0 || info.nNumberOfLinks!=1) { throw std::invalid_argument("Fixture image must be an ordinary single-link file"); }
        PACL oldAcl=nullptr;
        DWORD error=GetSecurityInfo(File.Get(),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION,nullptr,nullptr,&oldAcl,nullptr,&Original);
        if (error!=ERROR_SUCCESS) { throw std::system_error(error,std::system_category(),"Capture image ACL"); }
        SECURITY_DESCRIPTOR_CONTROL control=0; DWORD revision=0;
        if (!oldAcl || !GetSecurityDescriptorControl(Original,&control,&revision)) { LocalFree(Original); Original=nullptr; throw std::runtime_error("Fixture must have an explicit valid DACL"); }
        Protection=(control&SE_DACL_PROTECTED)!=0?PROTECTED_DACL_SECURITY_INFORMATION:UNPROTECTED_DACL_SECURITY_INFORMATION;
        EXPLICIT_ACCESSW access{};
        access.grfAccessPermissions=FILE_GENERIC_READ|FILE_GENERIC_EXECUTE;
        access.grfAccessMode=GRANT_ACCESS;
        access.grfInheritance=NO_INHERITANCE;
        access.Trustee.TrusteeForm=TRUSTEE_IS_SID;
        access.Trustee.TrusteeType=TRUSTEE_IS_UNKNOWN;
        access.Trustee.ptstrName=static_cast<LPWSTR>(sid);
        PACL updated=nullptr;
        error=SetEntriesInAclW(1,&access,oldAcl,&updated);
        if (error==ERROR_SUCCESS) { error=SetSecurityInfo(File.Get(),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION|Protection,nullptr,nullptr,updated,nullptr); }
        if (updated) { LocalFree(updated); }
        if (error!=ERROR_SUCCESS) { LocalFree(Original); Original=nullptr; throw std::system_error(error,std::system_category(),"Grant fixture image"); }
    }
    ScopedFileGrant::~ScopedFileGrant() {
        if (!Restored) { try { Close(); } catch (const std::exception& error) { std::cerr << "ACL_CLEANUP_FAILURE " << error.what() << '\n'; } }
        if (Original) { LocalFree(Original); }
    }
    void ScopedFileGrant::Close() {
        if (Restored) { return; }
        BOOL present=FALSE,defaulted=FALSE;
        PACL acl=nullptr;
        if (!GetSecurityDescriptorDacl(Original,&present,&acl,&defaulted) || !present) { throw std::runtime_error("Captured image DACL is missing"); }
        const DWORD error=SetSecurityInfo(File.Get(),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION|Protection,nullptr,nullptr,acl,nullptr);
        if (error!=ERROR_SUCCESS) { throw std::system_error(error,std::system_category(),"Restore fixture image ACL"); }
        Restored=true;
    }
}
