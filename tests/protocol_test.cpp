#include "bridge_protocol.h"
#include <cassert>
#include <cstring>
#include <iostream>

using namespace carrera;

static Message raw(const char* text) {
  Message m{};
  m.size = std::strlen(text);
  assert(m.size <= kMaxBody);
  std::memcpy(m.bytes, text, m.size);
  return m;
}

static Message reply(const char* text) {
  Message m = raw(text);
  assert(m.size < kMaxBody);
  m.bytes[m.size] = checksum(m.bytes + 1, m.size - 1);
  ++m.size;
  return m;
}

static void testCommand(const char* logical, const char* expectedWire) {
  uint8_t wire[kMaxBody + 2]{};
  const auto cmd = raw(logical);
  const size_t len = encodeRequest(cmd, wire);
  assert(len == std::strlen(expectedWire));
  assert(std::memcmp(wire, expectedWire, len) == 0);
}

int main() {
  testCommand("0", "\"0$");
  testCommand("?", "\"?$");
  testCommand("T26", "\"T26$");
  for (const char* body : {"=10", "J0012", ":10"}) {
    Message m = raw(body);
    m.bytes[m.size] = checksum(m.bytes, m.size);
    ++m.size;
    assert(validCommand(m));
  }
  assert(!validCommand(raw("F12345")));
  assert(!validCommand(raw("T27")));
  assert(!validCommand(raw("?1")));
  assert(!validCommand(raw("T*0")));

  assert(validReply(reply("05337"), '0'));
  assert(validReply(reply("?2214365871"), '?'));
  assert(validReply(reply("?:0123456793506"), '?'));
  assert(validReply(reply("?:777777770010000"), '?'));
  assert(validReply(raw("T0"), 'T'));
  assert(validReply(raw("J"), 'J'));
  assert(!validReply(raw("053370"), '0'));
  assert(!validReply(raw("?2214365870"), '?'));
  assert(!validReply(raw("?:0"), '?'));
  assert(!validReply(raw("T0"), 'J'));

  Decoder d;
  Message decoded;
  const Message ver = reply("05337");
  // Fragmented UART response; a delimiter is not part of the BLE body.
  for (size_t i = 0; i < ver.size; ++i) assert(!d.feed(ver.bytes[i], decoded));
  assert(d.feed('$', decoded));
  assert(decoded.size == 6 && validReply(decoded, '0'));

  d.feed('"', decoded);  // discard a UART command echo
  d.feed('0', decoded);
  assert(!d.feed('$', decoded));
  d.feed(0x00, decoded);
  assert(!d.feed('$', decoded));
  for (int i = 0; i < 70; ++i) d.feed('a', decoded);
  assert(!d.feed('$', decoded));
  for (size_t i = 0; i < ver.size; ++i) d.feed(ver.bytes[i], decoded);
  assert(d.feed('#', decoded));
  assert(validReply(decoded, '0'));

  const Message status = reply("?:777777770010000");
  for (size_t i = 0; i < status.size; ++i) d.feed(status.bytes[i], decoded);
  assert(d.feed('$', decoded));
  assert(decoded.size == 18 && validReply(decoded, '?'));
  std::cout << "All Carrera framing, checksum, ACK and stream tests passed.\n";
}
