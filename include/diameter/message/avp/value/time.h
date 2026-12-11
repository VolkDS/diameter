#ifndef DIAMETER_MESSAGE_AVP_VALUE_TIME_H
#define DIAMETER_MESSAGE_AVP_VALUE_TIME_H

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace diameter::message::avp::value {

/*
 * The Time format is derived from the OctetString Basic AVP Format. The string MUST contain four
 * octets, in the same format as the first four bytes are in the NTP timestamp format.  The NTP
 * timestamp format is defined in Section 3 of [RFC5905].
 *
 * This represents the number of seconds since 0h on 1 January 1900 with respect to the Coordinated
 * Universal Time (UTC).
 *
 * On 6h 28m 16s UTC, 7 February 2036, the time value will overflow. Simple Network Time Protocol
 * (SNTP) [RFC5905] describes a procedure to extend the time to 2104.  This procedure MUST be
 * supported by all Diameter nodes.
 */
class TimeBase
{
public:
    using value_type = uint32_t;
    using unix_t = std::chrono::system_clock::time_point;

    TimeBase(TimeBase const&) = default;
    TimeBase& operator= (TimeBase const&) = default;
    TimeBase(TimeBase&&) = default;
    TimeBase& operator= (TimeBase&&) = default;

    TimeBase(value_type ntp)
        : m_timepoint(ntp)
    {
        m_era = (ntp & 0x8000'0000) ? 0 : 1;
    }

    TimeBase(value_type ntp, uint32_t era)
        : m_timepoint(ntp),
          m_era(era)
    {
    }

    TimeBase(unix_t timepoint)
    {
        using Seconds = std::chrono::seconds;
        const int64_t unix_seconds
            = std::chrono::floor<Seconds>(timepoint.time_since_epoch()).count();
        if (unix_seconds < -m_diff_ntp_to_unix) {
            throw std::runtime_error("avp::Time: date before NTP era zero");
        }

        const auto offset = static_cast<uint64_t>(m_diff_ntp_to_unix);
        // Apply the epoch offset before converting negative Unix timestamps to unsigned.
        const uint64_t ntp = unix_seconds >= 0
            ? static_cast<uint64_t>(unix_seconds) + offset
            : static_cast<uint64_t>(unix_seconds + m_diff_ntp_to_unix);
        m_era = static_cast<uint32_t>(ntp >> 32);
        m_timepoint = static_cast<uint32_t>(ntp & 0xffff'ffffULL);
    }

    unix_t to_unix() const
    {
        using Seconds = std::chrono::seconds;
        using Duration = unix_t::duration;

        const uint64_t ntp = (static_cast<uint64_t>(m_era) << 32) | m_timepoint;
        const auto offset = static_cast<uint64_t>(m_diff_ntp_to_unix);
        const auto max_seconds = std::chrono::floor<Seconds>(Duration::max()).count();
        const auto min_seconds = std::chrono::ceil<Seconds>(Duration::min()).count();

        // Check the clock range before narrowing or converting seconds to clock ticks.
        if (ntp > static_cast<uint64_t>(max_seconds) + offset) {
            throw std::runtime_error("avp::Time: system_clock overflow");
        }
        const int64_t unix_seconds = ntp >= offset
            ? static_cast<int64_t>(ntp - offset)
            : -static_cast<int64_t>(offset - ntp);
        if (unix_seconds < min_seconds) {
            throw std::runtime_error("avp::Time: system_clock underflow");
        }
        return unix_t{std::chrono::duration_cast<Duration>(Seconds{unix_seconds})};
    }

    value_type value() const
    {
        return m_timepoint;
    }

    uint32_t era() const
    {
        return m_era;
    }

    constexpr size_t size() const
    {
        return sizeof(value_type);
    }

private:
    static constexpr int64_t m_diff_ntp_to_unix = 2'208'988'800;

    value_type m_timepoint;
    uint32_t m_era;
};

} // namespace diameter::message::avp::value

#endif
