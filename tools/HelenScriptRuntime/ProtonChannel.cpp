#include "ProtonChannel.h"
#include "OperationDeadline.h"
#include <ws2tcpip.h>
#include <array>
#include <charconv>
#include <stdexcept>
#include <system_error>

#pragma comment(lib, "ws2_32.lib")

namespace helen::script {
ProtonChannel::ProtonChannel() {
    WSADATA data{};
    const int status = WSAStartup(MAKEWORD(2, 2), &data);
    if (status != 0) { throw std::system_error(status, std::system_category(), "Proton Winsock startup"); }
}
ProtonChannel::~ProtonChannel() {
    if (Connection != INVALID_SOCKET) { closesocket(Connection); }
    if (Disconnected != WSA_INVALID_EVENT) { WSACloseEvent(Disconnected); }
    WSACleanup();
}
HANDLE ProtonChannel::ExitEvent() const {
    if (Disconnected == WSA_INVALID_EVENT) { throw std::logic_error("Proton channel was not initialized"); }
    return Disconnected;
}
void ProtonChannel::Wait(bool writing, Deadline deadline) const {
    sandbox::OperationDeadline::Require(deadline);
    const auto ms = sandbox::OperationDeadline::Remaining(deadline, 8000);
    timeval timeout{static_cast<long>(ms / 1000), static_cast<long>((ms % 1000) * 1000)};
    fd_set ready{}, failed{};
    FD_SET(Connection, &ready);
    FD_SET(Connection, &failed);
    const int count = select(0, writing ? nullptr : &ready, writing ? &ready : nullptr, &failed, &timeout);
    if (count == SOCKET_ERROR) { throw std::system_error(WSAGetLastError(), std::system_category(), "Proton channel wait"); }
    if (!count || FD_ISSET(Connection, &failed)) { throw std::runtime_error("Proton channel timed out or disconnected"); }
    sandbox::OperationDeadline::Require(deadline);
}
void ProtonChannel::Open(std::string_view digest, Deadline deadline) {
    if (Connection != INVALID_SOCKET || digest.size() != 64) { throw std::logic_error("Invalid Linux worker startup"); }
    std::array<char, 144> descriptor{};
    const DWORD size = GetEnvironmentVariableA("HELEN_PROTON_SESSION", descriptor.data(), static_cast<DWORD>(descriptor.size()));
    if (!size || size >= descriptor.size()) { throw std::runtime_error("Missing HelenHook Proton launcher session"); }
    const std::string_view value(descriptor.data(), size);
    const auto split = value.find(':');
    if (split == std::string_view::npos || split == 0 || split > 5 || value.size() != split + 130 ||
        value[split + 65] != ':' || value.substr(split + 1, 64).find_first_not_of("0123456789abcdef") != std::string_view::npos ||
        value.substr(split + 66).find_first_not_of("0123456789abcdef") != std::string_view::npos) {
        throw std::invalid_argument("Malformed Proton launch descriptor");
    }
    unsigned short port = 0;
    const auto parsed = std::from_chars(value.data(), value.data() + split, port);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + split || !port) {
        throw std::invalid_argument("Invalid Proton channel port");
    }
    Connection = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (Connection == INVALID_SOCKET) { throw std::system_error(WSAGetLastError(), std::system_category(), "Proton loopback socket"); }
    Disconnected = WSACreateEvent();
    if (Disconnected == WSA_INVALID_EVENT || WSAEventSelect(Connection, Disconnected, FD_CLOSE) != 0) {
        throw std::system_error(WSAGetLastError(), std::system_category(), "Proton disconnect event");
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(Connection, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
        const int error = WSAGetLastError();
        if (error != WSAEWOULDBLOCK) { throw std::system_error(error, std::system_category(), "Connect Proton broker"); }
        Wait(true, deadline);
        int pending = 0;
        int length = sizeof(pending);
        if (getsockopt(Connection, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&pending), &length) != 0 || pending) {
            throw std::runtime_error("Proton broker unavailable");
        }
    }
    const BOOL immediate = TRUE;
    if (setsockopt(Connection, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&immediate), sizeof(immediate)) != 0) {
        throw std::system_error(WSAGetLastError(), std::system_category(), "Configure Proton channel");
    }
    Write(std::as_bytes(std::span(value.data() + split + 1, 64)), deadline);
    std::array<char, 128> response{};
    Read(std::as_writable_bytes(std::span(response)), deadline);
    if (std::string_view(response.data(), 64) != value.substr(split + 66) ||
        std::string_view(response.data() + 64, 64) != digest) {
        throw std::runtime_error("Proton launcher identity or worker digest mismatch");
    }
}
void ProtonChannel::Write(std::span<const std::byte> bytes, Deadline deadline) {
    while (!bytes.empty()) {
        Wait(true, deadline);
        const int count = send(Connection, reinterpret_cast<const char*>(bytes.data()), static_cast<int>(bytes.size()), 0);
        if (count < 0 && WSAGetLastError() == WSAEWOULDBLOCK) { continue; }
        if (count <= 0) { throw std::runtime_error("Proton channel write failed"); }
        bytes = bytes.subspan(static_cast<std::size_t>(count));
    }
}
void ProtonChannel::Read(std::span<std::byte> bytes, Deadline deadline) {
    while (!bytes.empty()) {
        Wait(false, deadline);
        const int count = recv(Connection, reinterpret_cast<char*>(bytes.data()), static_cast<int>(bytes.size()), 0);
        if (count < 0 && WSAGetLastError() == WSAEWOULDBLOCK) { continue; }
        if (count <= 0) { throw std::runtime_error("Linux worker disconnected during exchange"); }
        bytes = bytes.subspan(static_cast<std::size_t>(count));
    }
}
void ProtonChannel::ConfirmExit(Deadline deadline) {
    std::array<char, 4> status{};
    Read(std::as_writable_bytes(std::span(status)), deadline);
    if (std::string_view(status.data(), status.size()) != "EXIT") { throw std::runtime_error("Unconfirmed Linux worker exit"); }
}
}
