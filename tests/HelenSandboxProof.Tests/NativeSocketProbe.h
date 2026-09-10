#pragma once
#include <windows.h>
namespace helen::sandbox::tests {
    /** @brief Tests native socket-device access without Winsock initialization or any network transmission. */
    class NativeSocketProbe {
    public:
        /** @brief Attempts an IPv4/IPv6 TCP/UDP endpoint and returns the exact translated native OS status. */
        static DWORD Open(bool ipv6,bool datagram);
    };
}
