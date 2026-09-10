#pragma once
#include <winsock2.h>
#include <stdexcept>
#include <system_error>
#include "WinsockSetupFailure.h"
namespace helen::sandbox::tests {
    /** @brief Balances Winsock startup for bounded native network probes. */
    class WinsockScope {
    public:
        /** @brief Requires Winsock 2.2; setup failure is not reported as network denial. */
        WinsockScope() { WSADATA data{}; const int error=WSAStartup(MAKEWORD(2,2),&data); if (error!=0) { throw WinsockSetupFailure(error); } }
        /** @brief Prevents unbalanced startup ownership. */
        WinsockScope(const WinsockScope&)=delete;
        /** @brief Releases the startup reference after all owned sockets close. */
        ~WinsockScope() { WSACleanup(); }
    };
}
