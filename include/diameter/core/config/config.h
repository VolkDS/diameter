#ifndef DIAMETER_CORE_CONFIG_CONFIG_H
#define DIAMETER_CORE_CONFIG_CONFIG_H

#include <chrono>
#include <cstdint>
#include <list>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>

#include <diameter/core/peer/info.h>
#include <diameter/core/peer/ipeer.h>

namespace diameter::core::config {

// Each link has follow parameters:
// - local Node
// - local Realm
// - local Hostname
// - local Role (client/server)
// - local Protocol (tcp/sctp)
// - local IPs
// - local Port
// ------------
// - remote IPs
// - remote Port
// - remote Protocol (tcp/sctp) - same as local
// - remote Role (client/server)
// - remote Hostname
// - remote Realm
// - remote Node

enum class AddrType : uint32_t
{
    TCP,
    SCTP
};

struct Addr
{
    std::vector<std::string> host;
    uint16_t port = 0;
    AddrType type = AddrType::TCP;

    bool operator== (const Addr& rhs) const noexcept
    {
        return (host == rhs.host && port == rhs.port);
    }

    bool operator!= (const Addr& rhs) const noexcept
    {
        return !operator== (rhs);
    }

    bool empty() const noexcept
    {
        return host.empty();
    }
};

struct LocalPeerConfig
{
    peer::PeerInfo info;
};

struct PeerConfig
{
    peer::IPeer::Role role = peer::IPeer::Role::INITIATOR;

    // Local side
    std::string local_peer_name;
    Addr local_addr;

    // Remote side
    std::string remote_host;
    std::string remote_realm;
    Addr remote_addr;

    // Security
    bool use_tls = false;

    // Timers
    peer::IPeer::Duration reconnect_timeout = std::chrono::seconds{10};
    peer::IPeer::Duration watchdog_timeout = std::chrono::seconds{30};
    peer::IPeer::Duration request_timeout = std::chrono::seconds{1};
};

struct AcceptorConfig
{
    std::string name;

    // Local side
    std::string local_peer_name;
    Addr local_addr;

    // Security
    bool use_tls = false;

    // Timers
    peer::IPeer::Duration capability_timeout = std::chrono::seconds{5};

    // Options
    bool allow_dynamic_peers = false;
};

struct Config
{
    using Acceptors = std::unordered_map<std::string, AcceptorConfig>;
    using LocalPeers = std::unordered_map<std::string, LocalPeerConfig>;
    using Peers = std::unordered_map<std::string, PeerConfig>;

    bool empty() const noexcept
    {
        return (acceptors.empty() && local_peers.empty() && peers.empty());
    }

    Acceptors acceptors;
    LocalPeers local_peers;
    Peers peers;

    std::optional<AcceptorConfig> get_acceptor_config(const std::string& name) const
    {
        auto it = acceptors.find(name);
        if (it == acceptors.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    std::optional<PeerConfig> get_peer_config(const std::string& name) const
    {
        auto it = peers.find(name);
        if (it == peers.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    std::optional<LocalPeerConfig> get_local_peer_config(const std::string& name) const
    {
        auto it = local_peers.find(name);
        if (it == local_peers.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    std::optional<LocalPeerConfig> get_local_peer_config_by_peer(const std::string& name) const
    {
        auto it = peers.find(name);
        if (it == peers.end()) {
            return std::nullopt;
        }
        return get_local_peer_config(it->second.local_peer_name);
    }

    void validate() const
    {
        for (const auto& [name, peer_config] : peers) {
            if (local_peers.find(peer_config.local_peer_name) == local_peers.end()) {
                throw std::invalid_argument(
                    "Peer '" + name + "' references unknown local peer '"
                    + peer_config.local_peer_name + "'");
            }
        }

        for (const auto& [name, acceptor_config] : acceptors) {
            if (local_peers.find(acceptor_config.local_peer_name) == local_peers.end()) {
                throw std::invalid_argument(
                    "Acceptor '" + name + "' references unknown local peer '"
                    + acceptor_config.local_peer_name + "'");
            }
        }
    }
};

} // namespace diameter::core::config

#endif
