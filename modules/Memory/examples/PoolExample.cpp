/// @file
/// @brief Connections recycled at addresses that never move, with NVLib::Memory.

#include <NVLib/Memory/Pool.hpp>

#include <cstddef>
#include <cstdlib>
#include <format>
#include <print>
#include <string>
#include <utility>
#include <vector>

namespace Memory = NVLib::Memory;

namespace {

    /// A client of a server: a type with a destructor, which an arena would refuse.
    struct Connection final {
        Connection(std::string address, int number) : peer(std::move(address)), socket(number) {}

        std::string peer;
        int socket;
    };

}

int main()
{
    constexpr int kClients = 100;

    // Chunks of 64 connections; nothing is allocated before the first one.
    Memory::Pool<Connection> connections;
    std::vector<Connection*> clients;
    clients.reserve(kClients);
    for (int socket = 0; socket < kClients; ++socket)
        clients.push_back(connections.create(std::format("10.0.0.{}", socket), socket));
    std::println("{} connections, room for {}", connections.size(), connections.capacity());   // 100 connections, room for 128

    // Every other client leaves; the next ones take their slots, and the pool does not grow.
    for (std::size_t index = 0; index < clients.size(); index += 2)
        connections.destroy(std::exchange(clients[index], nullptr));
    std::println("{} connections, room for {}", connections.size(), connections.capacity());   // 50 connections, room for 128
    for (std::size_t index = 0; index < clients.size(); index += 2)
        clients[index] = connections.create(std::format("10.0.1.{}", index), kClients + static_cast<int>(index));
    std::println("{} connections, room for {}", connections.size(), connections.capacity());   // 100 connections, room for 128

    // An object never moves: a pointer to it stays valid while it lives.
    std::println("{} on socket {}", clients[1]->peer, clients[1]->socket);   // 10.0.0.1 on socket 1

    // makeUnique(): the connection goes back to the pool at the end of its scope.
    {
        const Memory::Pool<Connection>::Pointer guest = connections.makeUnique("10.0.2.1", 2 * kClients);
        std::println("{} connections, with {}", connections.size(), guest->peer);   // 101 connections, with 10.0.2.1
    }
    std::println("{} connections", connections.size());   // 100 connections

    // Every connection goes back before the pool dies.
    for (Connection* const client : clients)
        connections.destroy(client);
    std::println("{} connections, room for {}", connections.size(), connections.capacity());   // 0 connections, room for 128

    return EXIT_SUCCESS;
}
