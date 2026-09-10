#pragma once
#include "WinsockScope.h"
#include "SocketHandle.h"
#include <string>
namespace helen::sandbox::tests {
    /** @brief Owns a loopback-only listening endpoint so network denial has a reachable positive control. */
    class LoopbackEndpoint {
        /** @brief Winsock outlives the listening socket. */
        WinsockScope Runtime;
        /** @brief Bound only to 127.0.0.1; never exposed to the LAN. */
        SocketHandle Listener;
        /** @brief Ephemeral local port assigned by the OS. */
        unsigned short Port;
    public:
        /** @brief Creates the test listener, failing explicitly if the control endpoint cannot be established. */
        LoopbackEndpoint() : Listener(socket(AF_INET,SOCK_STREAM,IPPROTO_TCP)),Port(0) {
            if (Listener.Get()==INVALID_SOCKET) { throw std::runtime_error("Loopback socket setup failed"); }
            sockaddr_in address{}; address.sin_family=AF_INET; address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
            if (bind(Listener.Get(),reinterpret_cast<const sockaddr*>(&address),sizeof(address))!=0 || listen(Listener.Get(),4)!=0) { throw std::runtime_error("Loopback listen setup failed"); }
            int length=sizeof(address);
            if (getsockname(Listener.Get(),reinterpret_cast<sockaddr*>(&address),&length)!=0 || address.sin_port==0) { throw std::runtime_error("Loopback port query failed"); }
            Port=ntohs(address.sin_port);
        }
        /** @brief Returns only the ephemeral port; the probe fixes its destination to loopback. */
        std::wstring GetPort() const { return std::to_wstring(Port); }
    };
}
