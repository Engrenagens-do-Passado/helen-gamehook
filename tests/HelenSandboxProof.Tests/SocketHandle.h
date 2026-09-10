#pragma once
#include <winsock2.h>
namespace helen::sandbox::tests {
    /** @brief Unique owner for a Winsock socket, which is not a CloseHandle resource. */
    class SocketHandle {
        /** @brief Adopted native socket; INVALID_SOCKET represents a failed creation. */
        SOCKET Value;
    public:
        /** @brief Adopts the socket without hiding a creation error from its caller. */
        explicit SocketHandle(SOCKET value) : Value(value) {}
        /** @brief Prevents double-closing a socket. */
        SocketHandle(const SocketHandle&)=delete;
        /** @brief Closes only the adopted socket. */
        ~SocketHandle() { if (Value!=INVALID_SOCKET) { closesocket(Value); } }
        /** @brief Returns a borrowed socket for the bounded probe operation. */
        SOCKET Get() const noexcept { return Value; }
    };
}
