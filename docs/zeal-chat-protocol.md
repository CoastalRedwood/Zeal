# Reserved Zeal machine messages

Zeal features can use raid chat or the existing configured tag channel without
displaying their transport messages as ordinary chat in compatible clients.

## Wire format

```text
ZT: <feature> <version> <feature-specific payload>
ZT: EXAMPLE 1 Sync
```

The example is illustrative, not an implemented feature. The prefix `ZT:` is
ASCII case-insensitive. It must start the message body (not occur later in
player speech). Existing `ZEALTAG | ...` and `ZT | ...` formats remain unchanged.
No target or nameplate change is required.

- Raid: `/rsay ZT: EXAMPLE 1 Sync` while in a raid. No Zt channel is required.
- Tag channel: send the same body to the configured, currently joined Zt
  channel. Other numbered channels are not reserved.
- Group, guild, tells and ordinary speech are not part of this protocol.

For raid-scoped traffic, raid chat avoids contributing to numbered-channel
traffic and should reduce unnecessary numbered-channel anti-spam triggers.
This is not a guarantee of immunity to server-side rate limits. Coalesce
requests and rate-limit traffic on either transport; avoid periodic spam.

## Developer API

Register a consumer using `Chat::add_zeal_message_callback`. It receives the
server-attributed sender, payload (with the envelope prefix and leading spaces
removed) and source transport (`Message::transport`: `Transport::RaidChat` or
`Transport::TagChannel`). Raid dispatch uses the raw incoming packet once;
numbered-channel dispatch uses the existing incoming chat hook.
Views are valid only during the callback. Each feature must check its own
namespace, version, syntax, sender and applicable group/raid authorization.
The transport provides no authorization, authentication beyond the game's
chat sender attribution, encryption or delivery guarantee. Do not execute
arbitrary commands from chat. Echoes and empty payloads are not dispatched.
No automatic joining, sending, retransmission or cross-route deduplication is
introduced; features should select the appropriate route.

## Visibility

- `/tag suppress on`: hide reserved messages and local echoes, independent of
  tag enablement and the Zeal Spam filter.
- `/tag suppress off` with `/tag filter on`: route raw messages to Zeal Spam.
- Both off: display messages in their original raid or numbered channel.

Protocol callbacks run independently of display policy. Unknown messages use
the same policy. The settings and defaults are unchanged. Older Zeal releases
and unmodified game clients may still display the messages.

## Testing

```sh
g++ -std=c++20 -Wall -Wextra tests/zeal_chat_protocol_test.cpp -o /tmp/zeal_chat_protocol_test
/tmp/zeal_chat_protocol_test
```

With two consenting testers, send `ZT: EXAMPLE 1 Sync` manually using raid
chat (including with no target, no Zt channel, and with a tagged target) and
a configured private tag channel. Verify single remote callback with correct
source, no local echo dispatch, and tag state unchanged. Check each filter
and suppression combination, disabled nameplates, normal and abbreviated
chat, timestamps, ordinary raid speech, legacy tags, group chat and an
unrelated numbered channel. After leaving/rejoining numbered channels, verify
the filter follows the configured channel rather than a stale slot.
Windows compilation and live client integration require validation.
