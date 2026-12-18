#ifndef DIAMETER_CORE_CONTROLLER_RECONNECT_CONTROLLER_H
#define DIAMETER_CORE_CONTROLLER_RECONNECT_CONTROLLER_H

#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>

#include <boost/asio/io_context.hpp>
#include <boost/asio/steady_timer.hpp>

namespace diameter::core::controller {

class ReconnectController
{
public:
    using Timer = boost::asio::steady_timer;
    using TimerPtr = std::shared_ptr<Timer>;
    using Duration = std::chrono::steady_clock::duration;

    using OnReconnectCb = std::function<void(const std::string&)>;

    explicit ReconnectController(boost::asio::io_context& ioc)
        : m_ioc(ioc)
    {
    }

    ReconnectController(ReconnectController const&) = delete;
    ReconnectController& operator= (ReconnectController const&) = delete;
    ReconnectController(ReconnectController&&) = delete;
    ReconnectController& operator= (ReconnectController&&) = delete;

    void set_on_reconnect_cb(OnReconnectCb&& handler)
    {
        std::lock_guard lock(m_mutex);
        m_on_reconnect_cb = std::move(handler);
    }

    bool schedule(const std::string& peer_name, const Duration& timeout)
    {
        auto timer = std::make_shared<Timer>(m_ioc);

        std::lock_guard lock(m_mutex);

        if (m_stopped) {
            return false;
        }

        auto [it, inserted] = m_timers.emplace(peer_name, timer);
        if (!inserted) {
            return false;
        }

        it->second->expires_from_now(timeout);
        it->second->async_wait([this, peer_name, timer](auto&&... args) {
            on_timeout(peer_name, timer, std::forward<decltype(args)>(args)...);
        });
        return true;
    }

    void cancel(const std::string& peer_name)
    {
        std::lock_guard lock(m_mutex);
        auto it = m_timers.find(peer_name);
        if (it == m_timers.end()) {
            return;
        }
        it->second->cancel();
        m_timers.erase(it);
    }

    void stop()
    {
        std::lock_guard lock(m_mutex);

        if (m_stopped) {
            return;
        }
        m_stopped = true;

        for (auto& [peer_name, timer] : m_timers) {
            timer->cancel();
        }
        m_timers.clear();
    }

private:
    using TimerMap = std::unordered_map<std::string, TimerPtr>;

    void on_timeout(const std::string& peer_name, const TimerPtr& timer,
        const boost::system::error_code& error)
    {
        OnReconnectCb reconnect_cb;
        {
            std::lock_guard lock(m_mutex);
            auto it = m_timers.find(peer_name);

            if (it == m_timers.end() || it->second != timer) {
                return;
            }
            m_timers.erase(it);
            reconnect_cb = m_on_reconnect_cb;
        }

        if (error || !reconnect_cb) {
            return;
        }

        reconnect_cb(peer_name);
    }

    boost::asio::io_context& m_ioc;
    TimerMap m_timers;
    OnReconnectCb m_on_reconnect_cb;
    std::mutex m_mutex;
    bool m_stopped = false;
};

} // namespace diameter::core::controller

#endif
