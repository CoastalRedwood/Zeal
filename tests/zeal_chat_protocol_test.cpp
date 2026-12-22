#include "../Zeal/zeal_chat_protocol.h"
#include <cassert>
#include <iostream>

using namespace Zeal::ChatProtocol;

int main() {
  constexpr int chat = 291, echo = 315;
  const auto unknown = parse("Alice tells ZtExample:1, 'ZT: BETA 1 Sync'");
  assert(unknown.reserved && unknown.sender == "Alice" && unknown.payload == "BETA 1 Sync");
  const auto own = parse("You tell ZtExample:1, 'zt:   BETA 1 Sync'");
  assert(own.reserved && own.sender == "You" && own.payload == unknown.payload);
  assert(parse("Alice tells ZtExample:1, 'Zt:Future 42'").reserved);
  const auto empty = parse("Alice tells ZtExample:1, 'ZT:'");
  assert(empty.reserved && empty.payload.empty());
  assert(!dispatch(empty, ChannelKind::Incoming));
  assert(suppress(empty, ChannelKind::Incoming, true));
  assert(!parse("Alice tells ZtExample:1, 'hi ZT: BETA'").reserved);
  assert(!parse("Alice tells ZtExample:1, 'ZT | ^Y^ | Alice | 42'").reserved);
  assert(!parse("Alice tells ZtExample:1, 'ZEALTAG | ^Y^ | Alice | 42'").reserved);
  assert(!parse("Alice tells ZtExample:1, ' ZT: BETA'").reserved);
  assert(!parse("Alice tells ZtExample:1, 'ZT: BETA").reserved);
  assert(!parse("ZT: BETA").reserved);
  assert(!parse("").reserved);
  assert(!parse("'ZT: BETA'").reserved);
  assert(!parse("Alice tells ZtExample:1, 'ZTEST:'").reserved);
  assert(is_tag_channel("ZtExample") && is_tag_channel("ZTexample") && is_tag_channel("ztexample"));
  assert(!is_tag_channel("Zt") && !is_tag_channel("General") && !is_tag_channel(""));

  for (int slot = 0; slot < kChannelCount; ++slot) {
    for (int color = 0; color < 400; ++color) {
      const auto kind = channel_kind(slot, color, chat, echo);
      assert((kind == ChannelKind::Incoming) == (color == chat + slot));
      assert((kind == ChannelKind::Echo) == (color == echo + slot));
      assert(suppress(unknown, kind, true) == (color == chat + slot || color == echo + slot));
      assert(!suppress(unknown, kind, false));
      assert(route_to_spam(true, kind, true) == (color == chat + slot || color == echo + slot));
      assert(!route_to_spam(true, kind, false));
      assert(!route_to_spam(false, kind, true));
      assert(dispatch(unknown, kind) == (color == chat + slot));
      assert(!dispatch({}, kind) && !suppress({}, kind, true));
    }
  }
  assert(is_reserved_display("Alice tells ZtExample:1, 'ZT: BETA'"));
  assert(is_reserved_display("[1] [Alice]: zt: BETA"));
  assert(is_reserved_display("[09:52] [1] [Alice]: ZT: BETA"));
  assert(is_reserved_display("[09:52:03 AM] Alice tells ZtExample:1, 'ZT: BETA'"));
  assert(!is_reserved_display("[1] [Alice]: Hi ZT: BETA"));
  assert(!is_reserved_display("[1] [Alice]: I said 'ZT: BETA'"));
  assert(!is_reserved_display("[1] [Alice]: ZT | ^Y^ | Alice | 42"));
  assert(!is_reserved_display("Alice tells ZtExample:1, 'hello ]: ZT: BETA'"));
  assert(channel_kind(-1, chat, chat, echo) == ChannelKind::Other);
  assert(channel_kind(10, chat + 10, chat, echo) == ChannelKind::Other);
  assert(!dispatch(own, ChannelKind::Echo));
  std::cout << "Zeal protocol tests passed\n";
}
