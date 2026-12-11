#ifndef DIAMETER_SERIAL_HEADER_HEADER_H
#define DIAMETER_SERIAL_HEADER_HEADER_H

#include <iostream>

#include <netpacker/netpacker.h>

#include <diameter/message/type_traits.h>
#include <diameter/serial/error.h>
#include <diameter/serial/header/command_flags.h>

// RFC 6733
// 3. Diameter Header
//
// 0                   1                   2                   3
// 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
// |    Version    |                 Message Length                |
// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
// | Command Flags |                  Command Code                 |
// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
// |                         Application-ID                        |
// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
// |                      Hop-by-Hop Identifier                    |
// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
// |                      End-to-End Identifier                    |
// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
// |  AVPs ...
// +-+-+-+-+-+-+-+-+-+-+-+-+-

namespace netpacker {

// clang-format off
template <typename OutputIt,
          typename T,
          diameter::message::is_diameter_message_header<T>* dummy = nullptr>
// clang-format on
OutputIt put(OutputIt possition, OutputIt last, const T& value)
{
    if (value.version != diameter::message::header::ProtocolVersionV::V01) {
        throw diameter::serial::InvalidProtocolVersion();
    }

    if (value.length > 0x00ffffffU || value.length < 20 || value.length % 4 != 0) {
        throw diameter::serial::InvalidMessageLength();
    }

    if (value.command_code > 0x00ffffffU) {
        throw diameter::serial::InvalidCommandCode();
    }

    auto pos = put(possition, last, value.version);
    pos = put(pos, last, value.length, 3);
    pos = put(pos, last, value.command_flags);
    pos = put(pos, last, value.command_code, 3);
    pos = put(pos, last, value.application_id);
    pos = put(pos, last, value.hop_by_hop);
    pos = put(pos, last, value.end_to_end);
    return pos;
}

// clang-format off
template <typename T,
          typename InputIt,
          diameter::message::is_diameter_message_header<T>* dummy = nullptr>
// clang-format on
T get(InputIt& possition, InputIt last)
{
    T value;

    value.version = get<decltype(value.version)>(possition, last);
    if (value.version != diameter::message::header::ProtocolVersionV::V01) {
        throw diameter::serial::InvalidProtocolVersion();
    }

    value.length = get<decltype(value.length)>(possition, last, 3);
    if (value.length < value.size()) {
        throw diameter::serial::InvalidMessageLength();
    }

    // The Message Length field is three octets and indicates the length
    // of the Diameter message including the header fields and the padded
    // AVPs. Thus, the Message Length field is always a multiple of 4.
    if (value.length % 4 != 0) {
        throw diameter::serial::InvalidMessageLength();
    }

    value.command_flags = get<decltype(value.command_flags)>(possition, last);
    value.command_code = get<decltype(value.command_code)>(possition, last, 3);
    value.application_id = get<decltype(value.application_id)>(possition, last);
    value.hop_by_hop = get<decltype(value.hop_by_hop)>(possition, last);
    value.end_to_end = get<decltype(value.end_to_end)>(possition, last);
    return value;
}

}

#endif
