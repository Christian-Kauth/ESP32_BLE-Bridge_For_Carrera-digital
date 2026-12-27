#pragma once

// Pure-C++ Carrera UART framing and validation, also used in host-side tests.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace carrera {

// A full version, status (including the longer firmware variant), timer or ACK
// fits inside a default BLE ATT notification payload (MTU 23 - 3 = 20).
constexpr size_t kMaxBody = 20;

struct Message {
  uint8_t bytes[kMaxBody]{};
  size_t size = 0;
};

inline uint8_t checksum(const uint8_t* data, size_t count) {
  unsigned sum = 0;
  for (size_t i = 0; i < count; ++i) sum += data[i];
  return static_cast<uint8_t>(0x30 + (sum & 0x0F));
}

inline bool nibble(uint8_t value) {
  return value >= 0x30 && value <= 0x3F;
}

// RaceHubOS sends the logical command bytes (without UART delimiters).
// Deliberately allow only normal racing commands, not firmware updates.
inline bool validCommand(const Message& cmd) {
  if (!cmd.size || cmd.size > kMaxBody) return false;

  switch (cmd.bytes[0]) {
    case '0':
    case '?':
      return cmd.size == 1;
    case 'T':
      if (cmd.size != 3 || cmd.bytes[1] < '1' || cmd.bytes[1] > '8') return false;
      break;
    case '=':
    case ':':
      if (cmd.size != 4) return false;
      break;
    case 'J':
      if (cmd.size != 6) return false;
      break;
    default:
      return false;
  }
  for (size_t i = 1; i < cmd.size; ++i) {
    if (!nibble(cmd.bytes[i])) return false;
  }
  return cmd.bytes[cmd.size - 1] == checksum(cmd.bytes, cmd.size - 1);
}

// PC-UNIT requests: a quote, the command, and a dollar sign. Delimiter bytes
// are NOT included in the Carrera protocol's command checksum.
inline size_t encodeRequest(const Message& cmd, uint8_t (&out)[kMaxBody + 2]) {
  if (!validCommand(cmd)) return 0;
  out[0] = '"';
  memcpy(out + 1, cmd.bytes, cmd.size);
  out[cmd.size + 1] = '$';
  return cmd.size + 2;
}

inline bool validReply(const Message& reply, uint8_t expected) {
  if (reply.size == 0 || reply.size > kMaxBody || reply.bytes[0] != expected) return false;

  if (expected == '0') {
    if (reply.size != 6) return false;
    for (size_t i = 1; i < 5; ++i) {
      if (reply.bytes[i] < '0' || reply.bytes[i] > '9') return false;
    }
  } else if (expected == '?') {
    const bool status = reply.size > 1 && reply.bytes[1] == ':';
    if (status ? (reply.size != 16 && reply.size != 18) : reply.size != 12) return false;
    for (size_t i = 1; i < reply.size - 1; ++i) {
      if (!nibble(reply.bytes[i])) return false;
    }
  } else {
    // Commands accepted by RaceHubOS return their command letter, optionally
    // followed by a nibble. Keep that real reply, never fabricate an ACK.
    if (expected != 'T' && expected != 'J' && expected != '=' && expected != ':') return false;
    return reply.size == 1 || (reply.size == 2 && nibble(reply.bytes[1]));
  }

  return reply.bytes[reply.size - 1] == checksum(reply.bytes + 1, reply.size - 2);
}

// UART returns the command letter and its reply followed by $ or #.
// Stream reads may be split or coalesced; malformed/overlong frames are
// discarded until the next terminator. Never fabricate substitute data.
class Decoder {
 public:
  void reset() {
    pending_.size = 0;
    discard_ = false;
  }

  bool feed(uint8_t byte, Message& completed) {
    if (byte == '$' || byte == '#') {
      const bool ready = !discard_ && pending_.size != 0;
      if (ready) completed = pending_;
      reset();
      return ready;
    }
    if (byte == '"' || byte < 0x20 || byte > 0x7E) {
      pending_.size = 0;
      discard_ = true;
      return false;
    }
    if (discard_) return false;
    if (pending_.size == kMaxBody) {
      pending_.size = 0;
      discard_ = true;
      return false;
    }
    pending_.bytes[pending_.size++] = byte;
    return false;
  }

 private:
  Message pending_;
  bool discard_ = false;
};

}  // namespace carrera
