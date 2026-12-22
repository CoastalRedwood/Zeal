# Reserved Zeal machine messages

Zeal features can share the existing configured tag channel without displaying
their transport messages as ordinary chat in clients that recognize this envelope.

## Wire format

```text
ZT: <feature> <version> <feature-specific payload>
ZT: RAIDDEF 1 Defensive 630 180
ZT: BETA 1 Sync
```

The examples are illustrative, not implemented features. The prefix `ZT:` is
ASCII case-insensitive. It must start the quoted message body (not occur later
in player speech). The existing `ZEALTAG | ...` and `ZT | ...` formats remain
unchanged. This is not a reserved global chat channel: suppression only applies
to the currently configured and joined `Zt...` nameplate tag channel. Incoming
messages and local echoes use the existing tag filtering/suppression settings.
Older Zeal releases and unmodified game clients may still display the messages.

## Developer API

Register a consumer using `Chat::add_zeal_message_callback`. It receives the
sender and payload (with the envelope prefix and leading spaces removed).
Views are valid only during the callback. Each feature must check its own
namespace, version, syntax, sender and applicable group/raid authorization.
The transport provides no authorization, authentication beyond the game's
chat sender attribution, encryption or delivery guarantee. Do not use it to
execute arbitrary commands from chat. Echoes and empty payloads are not
dispatched. Unknown messages are subject to the same display policy. No automatic joining or
sending is introduced, and server traffic is unchanged. Rate-limit any
feature's transmissions.

## Visibility

- `/tag suppress on`: hide reserved messages and echoes, whether or not tags
  or the Zeal Spam filter are enabled.
- `/tag suppress off` with `/tag filter on`: route raw messages to Zeal Spam.
- Both off: display messages in the normal numbered channel.

Protocol callbacks run independently of the display policy. The settings
and their defaults are unchanged; users who have not enabled suppression
may still see messages. No additional command, INI setting or UI is required.

## Testing

```sh
g++ -std=c++20 -Wall -Wextra tests/zeal_chat_protocol_test.cpp -o /tmp/zeal_chat_protocol_test
/tmp/zeal_chat_protocol_test
```

In game, use two consenting testers on a private configured tag channel.
Send `ZT: BETA 1 Sync` manually, testing each combination of existing tag
filter and suppress settings. Check outgoing echoes, disabled nameplates,
normal and abbreviated/timestamped chat, existing tags, ordinary speech,
and an unrelated channel. After leaving/rejoining channels, verify that the
filter follows the configured tag channel rather than a stale slot.
