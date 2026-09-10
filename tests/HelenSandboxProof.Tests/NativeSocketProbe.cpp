#include "NativeSocketProbe.h"
#include "NativeHandle.h"
#include <winternl.h>
#include <array>
#include <cstring>
#include <stdexcept>
#pragma comment(lib,"ntdll.lib")
namespace helen::sandbox::tests {
    DWORD NativeSocketProbe::Open(bool ipv6,bool datagram) {
        // FILE_FULL_EA_INFORMATION header (8), NUL-terminated EA name (16),
        // AFD_OPEN_PACKET (28). Layout follows System Informer's phnt/ntafd.h.
        std::array<unsigned char,52> packet{};
        constexpr char attribute[]="AfdOpenPacketXX";
        static_assert(sizeof(attribute)==16);
        packet[5]=15;
        packet[6]=28;
        std::memcpy(packet.data()+8,attribute,sizeof(attribute));
        packet[24]=datagram?0x11:0; // ConnectionLess and MessageMode endpoint flags.
        packet[32]=ipv6?23:2; // AF_INET6 or AF_INET.
        packet[36]=datagram?2:1; // SOCK_DGRAM or SOCK_STREAM.
        packet[40]=datagram?17:6; // IPPROTO_UDP or IPPROTO_TCP.
        wchar_t path[]=L"\\Device\\Afd";
        UNICODE_STRING name{sizeof(path)-sizeof(wchar_t),sizeof(path),path};
        OBJECT_ATTRIBUTES attributes{sizeof(OBJECT_ATTRIBUTES),nullptr,&name,0x40,nullptr,nullptr};
        IO_STATUS_BLOCK result{};
        HANDLE raw=nullptr;
        const NTSTATUS status=NtCreateFile(&raw,GENERIC_READ|GENERIC_WRITE|SYNCHRONIZE,&attributes,&result,nullptr,0,
            FILE_SHARE_READ|FILE_SHARE_WRITE,2,0x20,packet.data(),static_cast<ULONG>(packet.size()));
        NativeHandle endpoint(raw);
        if (status<0) { return RtlNtStatusToDosError(status); }
        if (status!=0 || !endpoint.Get()) { throw std::runtime_error("Native socket probe did not complete synchronously"); }
        return ERROR_SUCCESS;
    }
}
