#include "FixtureJournal.h"
#include "NativeHandle.h"
#include <filesystem>
#include <array>
#include <system_error>
namespace helen::sandbox {
    void FixtureJournal::Append(const std::string& record) {
        std::array<wchar_t,32768> path{};
        const DWORD length=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
        if (length==0 || length>=path.size()) { throw std::runtime_error("Fixture journal location unavailable"); }
        const auto journal=std::filesystem::path(path.data()).parent_path().parent_path()/L"ownership.log";
        NativeHandle file(CreateFileW(journal.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr));
        if (file.Get()==INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(),std::system_category(),"Open fixture ownership journal"); }
        DWORD written=0;
        if (!WriteFile(file.Get(),record.data(),static_cast<DWORD>(record.size()),&written,nullptr) || written!=record.size() || !FlushFileBuffers(file.Get())) {
            throw std::system_error(GetLastError(),std::system_category(),"Persist fixture ownership record");
        }
    }
    void FixtureJournal::Profile(const std::wstring& name) {
        std::string ascii;
        for (wchar_t symbol:name) {
            if (symbol<32 || symbol>126) { throw std::invalid_argument("Profile journal requires an ASCII identity"); }
            ascii+=static_cast<char>(symbol);
        }
        Append("P "+ascii+"\n");
    }
    void FixtureJournal::Worker(HANDLE process,DWORD id) {
        FILETIME created{},exited{},kernel{},user{};
        if (!GetProcessTimes(process,&created,&exited,&kernel,&user)) { throw std::system_error(GetLastError(),std::system_category(),"Record worker creation identity"); }
        const ULONGLONG time=(static_cast<ULONGLONG>(created.dwHighDateTime)<<32)|created.dwLowDateTime;
        Append("W "+std::to_string(id)+" "+std::to_string(time)+"\n");
    }
}
