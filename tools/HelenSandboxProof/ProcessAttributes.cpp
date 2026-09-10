#include "ProcessAttributes.h"
#include <system_error>
namespace helen::sandbox {
    ProcessAttributes::ProcessAttributes(DWORD count) {
        SIZE_T size=0;
        InitializeProcThreadAttributeList(nullptr,count,0,&size);
        if (GetLastError()!=ERROR_INSUFFICIENT_BUFFER || size==0) { throw std::system_error(GetLastError(),std::system_category(),"Attribute sizing"); }
        Storage.resize(size);
        if (!InitializeProcThreadAttributeList(Get(),count,0,&size)) { throw std::system_error(GetLastError(),std::system_category(),"Attribute initialization"); }
    }
    ProcessAttributes::~ProcessAttributes() { DeleteProcThreadAttributeList(Get()); }
    LPPROC_THREAD_ATTRIBUTE_LIST ProcessAttributes::Get() noexcept { return reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(Storage.data()); }
    void ProcessAttributes::Set(DWORD_PTR key,void* value,SIZE_T size) {
        if (!value || size==0) { throw std::invalid_argument("Required attribute value is empty"); }
        const auto* begin=static_cast<const unsigned char*>(value);
        Values.emplace_back(begin,begin+size);
        if (!UpdateProcThreadAttribute(Get(),0,key,Values.back().data(),size,nullptr,nullptr)) {
            const DWORD error=GetLastError();
            Values.pop_back();
            throw std::system_error(error,std::system_category(),"Required launch attribute");
        }
    }
}
