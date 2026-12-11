#ifndef DIAMETER_SERIAL_MESSAGE_H
#define DIAMETER_SERIAL_MESSAGE_H

#include <cstdint>

#include <netpacker/netpacker.h>

#include <diameter/message/type_traits.h>
#include <diameter/serial/error.h>

namespace netpacker {

// clang-format off
template <typename OutputIt,
          typename T,
          diameter::message::is_diameter_message<T>* dummy = nullptr>
// clang-format on
OutputIt put(OutputIt possition, OutputIt last, const T& value)
{
    uint64_t actual_length = value.header.size();
    for (const auto& avp : value.avps) {
        actual_length += avp.size();
        if (actual_length > 0x00ffffffU) {
            throw diameter::serial::InvalidMessageLength();
        }
    }

    // The caller owns header.length; validate it before writing any bytes.
    if (actual_length != value.header.length) {
        throw diameter::serial::InvalidMessageLength();
    }

    auto pos = put(possition, last, value.header);
    for (const auto& avp : value.avps) {
        pos = put(pos, last, avp);
    }
    return pos;
}

// clang-format off
template <typename T,
          typename InputIt,
          diameter::message::is_diameter_message<T>* dummy = nullptr>
// clang-format on
T get(InputIt& possition, InputIt last)
{
    T value;
    value.header = get<decltype(value.header)>(possition, last);

    const auto body_size = value.header.length - value.header.size();
    const auto message_end = skipbytes(possition, last, body_size);

    while (possition != message_end) {
        value.avps.emplace_back(
            get<diameter::message::avp::AVP>(possition, message_end));
    }

    return value;
}

}

#endif
