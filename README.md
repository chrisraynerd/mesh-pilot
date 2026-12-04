# Mesh Pilot

An independent, open-source, phone-free MeshCore terminal for ESP32 touchscreens.

Current development version: **0.28.2**.

**[Install Mesh Pilot from your browser](https://raynerd.co.uk/mesh-pilot/)** on
a supported display. See [browser installation and release packaging](WEB-INSTALLER.md).

For current menus, bot persistence and repeater tools, use [the user guide](QUICK-START.md).
The versioned sections below are a historical development record.

See [quoted channel replies](#quoted-channel-replies-021) and
[current bot controls and commands](#checkbox-bots-and-command-aliases-020).
Versioned sections below also document earlier behavior.
Bot replies now use a configurable per-channel interval (30 seconds by default);
the older per-sender and hourly limits described in historical sections are removed.
Start with [the short user guide](QUICK-START.md).
Public source: https://github.com/chrisraynerd/mesh-pilot
Licence: MIT; dependency notices are listed in THIRD_PARTY.md.

Independent touchscreen MeshCore messenger supporting the LCDWiki E32R28T
(2.8-inch ILI9341V / XPT2046) and ESP32-035
(3.5-inch ST7796 / XPT2046), both with 4 MB flash.
No WADAMESH code is used. The Heltec remains on its MeshCore companion firmware.

## Connecting and messaging

On first boot, hold each calibration cross and release between taps.
Calibration survives updates. Keep the Heltec powered nearby and the phone app
disconnected. Choose **Find MeshCore radios**, tap your Heltec, enter its six-digit
Bluetooth PIN and connect. The initial connection retries once if needed.
Bluetooth bonding remembers the radio and reconnects after a CYD restart without
storing the PIN. **Net > Auto on/off** changes startup reconnect behaviour.
Dropped links reconnect automatically while Auto link is enabled, using delays of
5, 10, 20, 40 and then 60 seconds. No PIN is silently guessed and no message is
automatically resent. **Back**, **Leave**, scanning, or turning Auto link off
cancels retry; **Saved** retries the remembered radio immediately. Missing/stale bonds require scanning and entering the PIN again.

Channels and contacts load from the Heltec after the handshake. Tap a channel,
then **Write**, type and **Send**. **ABC** changes case; **123** selects digits and
punctuation. Outgoing messages currently allow up to 120 ASCII characters.
**Inbox** shows direct messages. **Contacts > person > Message > Write** opens
a direct conversation. Incoming messages do not interrupt a draft or keyboard.
An unsent draft is saved locally after two seconds without editing and restored
for review after restart. Only one active draft is kept per radio; selecting a
different recipient clears it. No draft is sent or retried automatically.

Chat uses larger white body text in left/right message bubbles, with separate
sender, time and send-status labels. Conversations scroll
continuously instead of being split into pages. Drag the text downward to reveal
older messages and upward to return toward newer ones. **Latest** jumps to the
bottom; **Write** and **Back** remain fixed underneath. Received UTF-8 is decoded before rendering;
common emoji become small coloured icons or readable labels. Common Latin-1 accents
are rendered in message bodies; small labels use plain letters. Unsupported
non-emoji characters receive [character] labels; unsupported emojis are hidden
by default (Tools > Setup > Text controls this). Raw journal
bytes remain unchanged. Names in channel messages are sender-supplied text.

## Stylus scrolling (0.12)

Channel conversations, individual direct conversations and the direct inbox use
a continuous text timeline over the same latest 80 records. New conversations
open at the bottom; short conversations are bottom-aligned. New messages follow
the bottom only while already there. When reading older messages, the top
visible message/line stays anchored, including when retention removes an earlier
message. If the anchor itself ages out, the oldest retained text is shown.
**New messages v** appears when relevant messages arrive below the reading
position. **Latest v** returns to the bottom at any time.

Dragging uses held single-touch readings, a small movement threshold, a three-
sample median filter and release debounce. It has no momentum scrolling.
Gestures beginning in the message area consume the touch until release, so
dragging onto Write or Back does not activate a button. A scrollbar indicates
position. Completed 16-bit strips are painted offscreen before being pushed to
the LCD. A 16-row strip uses about 9.5 KB; allocation retries with smaller strips
down to a single row if memory is fragmented. The buffer is released on other
screens. An emergency direct-drawing fallback remains if even one row cannot fit. Existing time/name/message colours,
history storage, send controls and dim-to-wake behaviour are retained.

Boot fixtures cover scroll bounds, follow versus hold behaviour, relevant versus
unrelated arrivals, stable anchors after an append and after an oldest-message
eviction, and the jump to latest. No test messages are written to the journal
or sent over the radio. Physical drag feel requires user review.

## Standalone operation (0.10)

- **Setup** on the channel screen shows Heltec battery voltage, radio storage
  when reported, and this screen's storage usage. Voltage is reported directly;
  no unreliable battery percentage is invented. Zero/implausible readings are
  labelled unavailable. This is the Heltec's battery, not a separate CYD battery.
- Brightness and automatic dimming are saved on the CYD. After a minute without
  touch, dimming lowers the backlight while Bluetooth and reception continue.
  The first tap wakes it and is consumed, preventing an accidental button press.
- Channel buttons, the direct inbox and contact rows display unread counts.
  Opening a conversation marks messages read; messages remain unread while the
  display is dimmed and are marked when the conversation is woken. Markers are stored per radio in
  a small checksummed, atomically replaced local file; interrupted/corrupt marker
  files fall back to unread rather than changing message history. Counts cover
  the latest 80 messages kept in RAM. Incoming messages preserve a scrolled reading position
  and a compose draft instead of moving the reader to a different position.
- An unexpected Bluetooth drop preserves the draft in RAM and returns to the
  conversation/composer after a successful reconnect. Manual Leave cancels
  retries. Missing/failed pairing stops retries and asks for a PIN through the
  normal pairing screen. A timeout in an optional battery query disables it for
  the automatic reconnect cycle, leaving messaging available.
- USB diagnostics: **STATUS?** prints only connection state, battery, contact
  count, unread count and retry status. **LINKTEST** deliberately drops only
  the local Bluetooth connection to verify recovery; it transmits no RF message.

## Draft recovery (0.11)

Unsent text is stored in a checksummed per-radio local draft file, with atomic
replacement. The original destination public key is kept for a direct draft.
Channel drafts store only a fingerprint of the channel key and are not restored
onto a slot with a different key. The local draft file contains message text,
like the existing journal; it stays on the screen's flash and is not published.
There is one active draft per radio. A sudden cut during the two-second save
delay can lose the latest edit. Accepted sends remove the saved draft. If power
is lost before that removal finishes, review any restored text before sending.

USB **STORAGETEST** uses a reserved synthetic namespace to check read-marker and
draft replacement, corruption rejection, destination/fingerprint matching and
the production restore path. It restores the user's RAM state and removes its
temporary fixture files. It does not send an RF message or modify user journals.

Build time now lives in a generated header under .pio, avoiding a full rebuild
of every dependency just to refresh the application clock baseline.

## Contacts, nodes and custom channels (0.9)

- **Contacts** on the channel screen opens people by default. **Net → Nodes**
  starts with all known node types. Both lists have a cycling type filter,
  **Find** by name/key prefix, and alphabetical sorting with favourites first.
  Filters include all, people, repeaters, rooms, sensors, favourites and heard
  this session. Blank search clears the search. P/R/G/S identifies node type;
  green means an advert was heard this session, not proof of a working route.
- Tap a row for details. **Fave/Unfav** updates the Heltec's favourite flag.
  **Message** opens a person's conversation. Repeaters/rooms retain **Status**;
  **Find path** is available as before. Neither loading nor browsing sends an
  RF probe. **Load** refreshes the radio's contact table.
- **Edit** allows renaming and type changes, confirmed removal and resetting
  the saved route. Updates preserve the full received contact frame, including
  other flag bits, path, original UTF-8 name until edited, GPS and advert time.
  Radio contact writes may take five seconds to reach permanent storage; keep
  the Heltec powered during that interval. A reported route update requires a
  reload before renaming/favouriting, so an older cached route is not restored.
- **Add** accepts a name, type and full 64-digit hexadecimal public key. A
  newly entered contact starts without a saved route. Manual public-key entry
  is supported; QR codes/contact URI import are not yet implemented.
- New full adverts may describe nodes that are not saved on the radio. They
  are conservatively labelled **New** until a contact-table reload or explicit
  save confirms storage. **Edit → Save** adds one without retyping its key.
  Direct messaging requires saving first. Radio contact-deleted/full events
  are handled, and confirmation uses the intended key even if the list changes.
- **Channels → Manage** shows every supported slot, including empty ones.
  Tap a slot, enter a name and choose **#channel** or a shared private key.
  Hashtag keys use the first 16 bytes of SHA-256 of the exact typed name;
  names are case-sensitive and anyone knowing the name can derive its key.
  **Enter key** accepts 32 hexadecimal digits to join a private channel;
  **New key** uses the ESP32's random source to create a 16-byte key.
  Give intended members the same name and key. Keys are displayed only in the
  channel editor and are never included in serial logs or message history.
- **Save** and **Remove** have confirmation screens. Changes are sent to the
  Heltec and read back before the local channel list changes. Replacing the
  key starts a new local chat view for that slot; a journal boundary preserves
  the earlier raw records without showing them under the new channel identity.
  Existing stored records and Bluetooth/touch settings survive app-only upload.

Protocol reference: https://github.com/meshcore-dev/MeshCore/blob/main/docs/companion_protocol.md

## Temporary send feedback

The existing bottom line shows sending status without adding permanent chat rows.

- **Radio accepted; listening for a repeat** confirms local command acceptance.
  Channel sends are watched for 45 seconds. A byte-for-byte encrypted-payload
  match in a relayed flood with a nonempty path shows **Repeat heard**. This
  confirms an echoed copy, not delivery to a particular recipient.
- **No repeat heard; unconfirmed** does not establish delivery failure: the
  outgoing message or return copy may have followed a different path or RX
  notifications may have been missed.
- Direct messages match the radio's expected acknowledgement tag. **Delivered**
  confirms receipt at the recipient radio, not reading by the person. **No ACK**
  is unconfirmed; the return acknowledgement may have been lost.
- Results disappear after about twelve seconds. Four recent sends are tracked;
  late evidence can still match for three minutes if its slot remains available.
  Restart/disconnect ends tracking. No automatic resends occur in this client.
  A rejected command retains the draft; timeout/write failure may already have
  transmitted, so check before manually retrying.

Echo correlation reconstructs MeshCore AES/HMAC payloads using the original
UTF-8 node name, channel key, send epoch and exact text. Scoped/unscoped flood
paths and one-, two- and three-byte path identifiers are validated. Keys remain
in RAM and never enter serial logs or message journals.

## History and clock

The CYD polls the radio queue every three seconds, immediately continuing when
messages are waiting. Full received frames are journalled before requesting the
next message. This consumes the Heltec's offline queue, so collected messages
may not later appear in the phone app. History belongs to this screen, per radio
address. The latest 80 records are loaded in RAM; the raw journal persists up to
512 KiB per radio. Storage failure/fullness pauses reception rather than silently
overwriting old history. App-only uploads preserve history, bonding and calibration.

Times are UTC. Received messages retain the sender's timestamp. The radio clock
is accepted only if at least as recent as the terminal's build/saved lower bound.
**Net > Clock** accepts twelve digits, **YYYYMMDDhhmm** in UTC, with calendar
validation. USB at 115200 baud accepts **TIME UnixSeconds** followed by newline;
**CLOCK?** reports time and source. Local corrections are sent to the Heltec,
which may reject backwards changes. Local time is retained if the radio rejects.
A checkpoint is saved each minute; full power loss cannot reveal elapsed off-time,
so the build/checkpoint fallback is explicitly approximate. Old recorded times
are not rewritten. Bluetooth connection itself proves only screen-to-radio access.

## Network checks

**Net > Read stats** reads local radio counters and queue length. Counters are
since Heltec boot; changes are relative to the first read this connection.
RX indicates reception and TX indicates local transmissions, neither establishes
end-to-end delivery. Frequency/bandwidth/SF/coding rate are read, not modified.

**Net > Nodes > repeater/room > Status** sends one status request using its
saved route. **Find path** sends one flood discovery request. Only a matching
remote reply establishes a round trip. Path results show outward/back hop counts;
zero means no intermediate repeater. Timeout can reflect coverage, stale routes,
permissions, unsupported firmware or lost packets. Opening lists, loading contacts
and reading local stats send no RF probes. No remote tests repeat automatically.

## Build, installation and recovery

For a normal checkout, install PlatformIO and run `pio run` in this directory.
The included platformio.ini pins the target and dependencies. Set the upload port
for your own computer. The application-only install command below preserves an
existing compatible partition table; a fresh board needs the bootloader and
partition table generated by PlatformIO as well.

For the original development workspace run
`outputs/cyd-mesh-terminal/build.ps1` in PowerShell.
It uses the bundled Python/PlatformIO environment and a temporary R: alias to
avoid Windows long-path compiler failures. Platform espressif32 is pinned to
6.10.0, Arduino/esp32dev with huge_app partitioning. Libraries are TFT_eSPI 2.5.43,
NimBLE-Arduino 1.4.3 and the pinned XPT2046 commit in platformio.ini.
The TFT_eSPI TOUCH_CS warning is expected: touch uses its own controller/library.

Application-only update with esptool 5 (verify the port and CYD MAC first):

```
python -m esptool --chip esp32 --port COM8 --baud 460800 write-flash 0x10000 firmware.bin
```

The saved prototype binaries contain only the application: never flash them at 0.
Existing huge_app layout: NVS 0x9000, otadata 0xe000, app 0x10000 (3 MiB),
LittleFS 0x310000 (896 KiB), coredump 0x3f0000. Flash only the CYD, not the Heltec.
USB identity: ESP32-D0WD-V3 rev 3.1, 4 MB. Verify your own device identity before flashing.

In the original development workspace, the sibling
**device-backup/original-cyd-flash.bin** is the original full 4 MiB
image with SHA-256 recorded alongside. Restoration writes that full backup at
address 0 and replaces the prototype, calibration, bonds and stored history.
Keep it separate; ordinary updates must not overwrite it or the data partitions.

## Hardware reference

https://www.lcdwiki.com/2.8inch_ESP32-32E_Display

Display: SCK14, MOSI13, MISO12, CS15, DC2, reset tied to EN, backlight21.
Touch on separate HSPI: SCK25, MOSI32, MISO39, CS33, IRQ36.

## Verification history

- Original flash backed up before modifications; device identity and 4 MB verified.
- 0.1-0.3: user confirmed touch calibration, Heltec discovery, encrypted connection,
  channels, keyboard and local message queue acceptance.
- 0.4: network diagnostics compiled/flashed and boot fixtures passed; remote tests
  timed out, leaving repeater reachability unconfirmed.
- 0.5: user confirmed the saved 23:09 UTF-8 message became readable. Encrypted
  bonded reconnection without a PIN was observed after restart.
- 0.6: UTC synchronisation was acknowledged by Heltec; after restart the clocks
  matched epoch 1793402684, 23:24:44 UTC on 30 October 2026. Calendar checks passed.
- 0.7: compact coloured chat compiled/flashed and booted with automatic reconnect.
- 0.8: delivery crypto/framing fixtures passed at boot, automatic encrypted
  reconnection worked and clocks matched. User observed **No repeat heard /
  unconfirmed**, validating the timeout feedback, not successful relaying.
- 0.9: compiled and installed with verified flash hash on the confirmed CYD.
  Final application size 771,616 bytes (765,037 bytes linked flash usage),
  static RAM 41,108 bytes; free heap at Ready 195,072 bytes. Boot passed message,
  Unicode, network, clock, AES/HMAC/ACK, channel-key/read-back and management
  fixtures. Management checks exercised people/repeater/favourite filters,
  case-insensitive search, favourite-first sorting, contact frame preservation,
  new-contact route defaults and journal boundary replay without BLE writes.
  Automatic encrypted/bonded reconnect succeeded, clocks matched, all 40
  channel slots were read and a complete list of 121 contact frames loaded.
  Normal receive polling resumed without overflow. Physical navigation and
  user-selected contact/channel writes await user testing.

Release SHA-256: `90ffb8cb5bd4ef020831e2285b4225141f5186cdc85373a8c7716324446e736d`.
**Net > Leave** disconnects without clearing saved bonding or history.

No RF test messages are transmitted by boot fixtures or installation checks.

### 0.10 hardware verification

Compiled and flashed with verified hashes. Boot passed all existing fixtures and
the new battery parsing, retry/wraparound, unread isolation and read-marker
fixtures in RAM. A diagnostic local BLE disconnect produced a five-second retry
and authenticated automatic reconnection without a PIN or resend. A later status
query reported ready=1, 121 contacts and Heltec battery **3999 mV**. Five messages
in the current local history were counted unread. Display interaction, dim/wake
feel and real-world notification use still need human review.

## Scope at the early standalone checkpoint (historical)

Mesh Pilot is a usable standalone messaging client, not full phone-app parity.
Maps/GPS UI, room-server login/conversations, camera-based QR import and advanced
radio configuration are not implemented. Read/unread counts cover the 80 recent
messages held in RAM. Over-the-air repeat/recipient-ACK success depends on the
actual mesh and has not been demonstrated by these local hardware checks.
Touch ergonomics, contact/channel config writes and live RF use still benefit
from human testing. The v0.9.0 checkpoint preserves the earlier user-tested UI.

### 0.11 hardware verification

Installed on the confirmed CYD with verified flash hashes. The final app image
is 795,648 bytes; SHA-256:
`287505676fb1eb95a8c459655e7d32699bac3b6b9b274d0b49bb963d49fc2c77`.
Boot passed protocol, Unicode, clock, delivery, management, terminal and draft
codec fixtures. Free heap at Ready was about 194 KB.

The isolated on-device storage test passed read-marker save/replacement, corrupt
marker rejection, draft save/replacement, channel fingerprint matching, direct
draft restoration and corrupt draft rejection. Test files were removed and the
user's RAM state restored. A diagnostic BLE disconnect then automatically
recovered a complete session: ready=1, battery 3999 mV, at least 121 known
contacts, five unread messages and no synthetic draft left behind. No test RF
message was sent. Screen brightness/dimming and wake-button ergonomics await
human interaction; draft persistence is verified through the production storage
and restore helpers without injecting a draft into a user's journal.

### 0.12 hardware verification

Compiled and flashed the application-only image with verified hashes. Boot
passed all existing checks plus scroll-model and timeline-anchor fixtures;
automatic encrypted/bonded reconnection succeeded. Free heap at Ready was
191,320 bytes before opening a chat buffer. The user confirmed scrolling felt
good, but reported flashing. UART diagnosis then showed the full-size buffer
had failed to allocate and the screen was using direct drawing. No test RF message was sent and message journals were preserved.

### 0.12.1 flicker correction

The full-size drawing buffer in 0.12 required a contiguous 38 KB allocation.
Live diagnostics showed **low-memory fallback** despite 120 KB total free heap,
which caused a visible background clear on each frame. The replacement renders
completed 16-bit strips, normally 16 rows at a time, before updating the LCD.
This avoids the large contiguous allocation and keeps exact RGB565 colours.
Allocation can shrink to a one-row strip using 594 bytes. A RAM reference-image
fixture compares pixels between complete and strip-rendered images, including
text crossing strip and viewport boundaries. It performs no display or RF writes.

## Nearby discovery and flood adverts (0.13)

**Net > Discover > Discover nearby > Scan** sends one zero-hop discovery request
and listens for 30 seconds. Only matching replies to that request appear here;
the saved Nodes list remains separate. Up to 32 unique repeaters are shown.
A reply confirms a direct two-way radio exchange at that moment, not onward mesh
coverage or delivery of a channel message. Hidden, forwarding-disabled, older or
rate-limited repeaters may not reply, so an empty result is inconclusive.

Tap a result for request SNR measured by the repeater, reply SNR/RSSI measured by
the Heltec, and reply age. Existing contacts supply names; unknown keys use a
short public-key label. **Contact details** opens an existing record or a new
repeater record for review and explicit Save. Discovery responses are not signed;
this is a reachability indication, not authenticated proof of identity.

**Net > Discover > Flood advert > Send flood advert** announces the Heltec's name
and public key, plus location if its existing advert policy enables location.
Repeaters may relay it under the radio's existing flood scope. The command's OK
means the local radio accepted the advert, not that another radio received it.
It does not solicit responses and is not a repeater search.

Both actions require a tap, send once, and have a 60-second retry cooldown.
Neither runs on boot/reconnect or automatically repeats. Discovery needs
companion protocol v8 or newer. Command failure/timeouts remain unconfirmed.
Read stats is now beside Leave on the Network checks screen.

Protocol sources: [MeshCore control payloads](https://github.com/meshcore-dev/MeshCore/blob/main/docs/payloads.md),
[companion commands and control pushes](https://github.com/meshcore-dev/MeshCore/blob/main/examples/companion_radio/MyMesh.cpp),
and [repeater discovery responder](https://github.com/meshcore-dev/MeshCore/blob/main/examples/simple_repeater/MyMesh.cpp).

Boot fixtures exercise request encoding, signed signal values, current-tag
matching, stale/truncated/routed/non-repeater rejection, self exclusion,
deduplication, capacity, expiry across clock wrap, and separation of local OK
from a received discovery reply. They do not transmit any RF requests.

## Connection dashboard, saved results and coverage book (0.14)

**Net** now opens a connection dashboard. It separately reports the Bluetooth
link, the age of the last received RF packet, and the age/source of the last
matched repeater/path reply or direct ACK. Evidence is scoped to the current
radio session and labelled historical; there is no permanent green "mesh
connected" indicator. The latest nearby search shows its age and outcome.
**Net > Stats** retains local counters, Clock, Auto link and Leave.

Hold a message still for about 0.7 seconds, then release to inspect it. Incoming messages are identified
as received. Older outgoing messages without stored evidence say their result
was not recorded. New send attempts also appear under **Net > Sent**, including
rejected requests that left their draft intact. The latest 80 attempts per radio
retain timestamps, destination labels and the outcome (radio acceptance,
matched repeat/ACK, timeout, rejection, unavailable tracking or interruption).
Results are stored separately from the existing journal using a checksummed,
versioned, atomically replaced file. Positive evidence is never overwritten by a
later local acknowledgement or timeout. Late evidence can upgrade an uncertain
result while its existing three-minute tracking window remains available.
A restart/disconnection ends unfinished tracking and does not resend anything.
Unread markers, channel boundaries and original message journal formats remain
unchanged. Results that cannot be saved are flagged; old messages do not gain
invented delivery results.

Each send freezes its original text/destination before requesting transmission,
so edits or navigation while awaiting a reply cannot attach the result to a
changed draft. A successful local acceptance only clears the matching draft.
The next outgoing timestamp also advances past saved outgoing records, making
new result IDs distinct across restart. An ambiguous send-command timeout now
reconnects before accepting more commands, preventing a late reply from being
assigned to a subsequent send.

**Net > Coverage > New test** opens a place-name editor and a Start test button.
The test sends one standard nearby discovery request and listens for 30 seconds,
using the same firmware checks and 60-second cooldown as ordinary discovery.
Naming a place does not supply GPS coordinates. The latest 12 tests per radio
are retained, with up to 32 unique full public keys and request SNR, response
SNR and response RSSI. Tap a saved test, then a repeater, to compare the readings.
**Again** prepares another test at that place; it does not transmit by itself.

An empty completed test is inconclusive. A rejected command, uncertain write,
Bluetooth interruption or interrupted reboot has its own result. The record is
saved before requesting RF; if initial storage fails no test is transmitted.
Changes during listening are checkpointed, and the final result is saved when
the window closes. Interrupted saved tests are marked incomplete on reload.
Only matching fresh replies from this scan enter its notebook record. Existing
contacts are never counted as replies. Historical identity labels can reflect
the current saved contact name; full public keys identify the measured nodes.

The notebook uses a second checksummed, atomic file. Streaming reads/writes
avoid a large contiguous serialization buffer. No private channel keys enter
either new file; both are local, per radio and excluded from Git. Test and send
timestamps are UTC, with approximate-clock flags retained when applicable.

Boot fixtures cover result codecs, invalid flags/lengths, stable positive
results, late confirmations, restart recovery, signed readings, deduplication
and limits. USB **FIELDTEST** uses a reserved temporary namespace to exercise
production save/load, replacement, empty results, all 80 send records, all
12 x 32 coverage replies, and checksum/truncation rejection. It restores user
RAM and removes fixture files. **FIELD?** prints only counts and storage flags.
Neither command sends RF messages. Live UI feel and positive RF outcomes still
require testing on the actual mesh.

### 0.14 hardware verification

Application-only image installed on the confirmed CYD with a verified flash
hash; image size 846,176 bytes (839,605 bytes linked flash), static RAM 43,564
bytes, boot free heap about 189 KB. SHA-256:
`f3f89081b5830701c055f09dce6883653ddce5812fb18161b2fe01905e767615`.
All boot fixtures passed. Encrypted bonded reconnection succeeded and the radio
loaded 147 contacts. The isolated FIELDTEST passed, including the full on-disk
bounds and corruption rejection; a subsequent diagnostic confirmed no synthetic
results/tests remained in user RAM. User status remained ready=1, no retry,
no draft, and Heltec battery 4069 mV. These installation checks transmitted no
RF test messages. Positive over-the-air discovery, repeat and recipient-ACK
results still depend on coverage and remain unverified by these checks.

## Guided antenna comparison (0.15)

Open **Net > Coverage > Antennas > New**. Name the place and the two antennas,
then select one repeater by its full public key from known repeaters or the
current nearby-discovery results. Creating the comparison transmits nothing.
The tool retains the latest four comparisons per Heltec, independently of the
coverage notebook and message journal.

The sequence is **A first > B > A again**. Open **Run stage**, fit the named
antenna, and press **Run this stage**. Power the Heltec off before swapping
antennas; reconnect before starting the next stage. Keep the same location,
height, orientation, cable arrangement and radio settings. The tool records the
reported frequency/bandwidth/SF/coding-rate profile and TX power; it blocks
starting another stage if those handshake-reported settings have changed.
It does not change any radio settings. External configuration changes while
connected are not continuously polled; reconnect after such changes.

Each stage makes at most three completed, locally accepted discovery attempts,
using the existing 30-second response window and at least 60 seconds between
requests. A full stage normally takes 2 minutes 30 seconds, plus any existing
cooldown or local-command wait. Pressing Run authorizes this finite batch only;
advancing to a different antenna always needs another tap. Other network probes
are blocked during the batch, while message reception continues. Stop or Back
from the stage screen stops future requests. An already transmitted request
cannot be recalled; its remaining discovery window may still need to close.
Bluetooth loss/restart pauses the batch and never resumes RF automatically.
Rejected commands, uncertain writes, cancellations and interrupted windows are
retained as excluded samples, with up to eight total attempts per stage.

Only the first matching fresh reply from the selected full public key counts
for a given request; other repeaters and duplicate replies cannot inflate its
success count. No multi-hop route is substituted. Completed accepted requests
without a matching response count as no reply, not proof of transmission failure.
The Samples screen retains individual outcomes and measurements. SNR reported
by the repeater measures the request; reply SNR and RSSI are measured at Heltec.

Results show reply fractions and median request SNR, reply SNR and reply RSSI
separately for A first, B and A again. A conclusion needs three eligible attempts
per phase and at least two target replies in each phase. The conservative
small-trial rule flags changed conditions if the two A phases have different
reply counts, median SNR differs by over 2 dB in either direction, or median
RSSI differs by over 3 dB. When those checks pass, a stronger-SNR description
requires at least a 2 dB change in both directions against the mean of the two
A medians, consistent RSSI direction and no worse reply count. Otherwise it
reports mixed readings or no clear signal advantage. These are transparent
heuristics, not calibrated gain, statistical significance or an antenna quality
percentage. The tool cannot measure SWR, impedance, reflected power or tuning.

Records are stored in a checksummed, versioned, atomically replaced `.antenna`
file per radio, excluded from Git. In-progress samples load as interrupted;
completed samples remain available after power-off antenna swaps. Storage
failure stops automatic testing; a sample is saved before requesting RF.
Boot fixtures cover codecs, signed values, wrong-target/duplicate rejection,
recovery, medians and all comparison outcomes. USB **ANTTEST** uses a reserved
namespace to check maximum-size persistence, replacement, recovery and damaged
file rejection without RF or user records. **ANT?** prints counts and run/storage
flags only. Synthetic fixtures do not supply real-world antenna conclusions.

### 0.15 hardware verification

The final application-only image was flashed with a verified hash on the
confirmed CYD. Image size: 869,136 bytes; linked flash: 862,561 bytes; static
RAM: 44,140 bytes; boot free heap: 188,880 bytes. SHA-256:
`56c5fc789a6ee3974e6492f13e7e8debd936e489ff52918f5a8fd4c2a9da6cd1`.
All boot fixtures passed, including both stronger-reading directions, mixed and
similar readings, changed-condition and insufficient/incomplete outcomes.
The isolated antenna storage test passed maximum-size persistence, replacement,
interrupted-record recovery, checksum and truncation rejection. Synthetic records
were removed. Encrypted automatic reconnection succeeded, radio contacts loaded,
and the existing coverage record remained present. No antenna-test RF request
was sent by these installation checks. Real antenna comparisons require a
repeatably reachable target and unchanged physical conditions.

A Bluetooth reconnection on the same radio returns to the saved antenna stage
or results view where possible, with testing paused. A full CYD restart requires
opening the saved comparison again. Neither path resumes transmissions by itself.

### 0.15.1 deliberate message-details gesture

Short taps no longer open message details. Hold still for at least 700 ms of
observed touch, then release. Any recognised scroll, a six-pixel excursion in
either direction, invalid coordinates or a gap of over 100 ms between samples
permanently cancels details for that gesture. Returning to the starting point
does not re-enable it. Existing scroll filtering, release debounce and buffered
rendering remain unchanged. Boot fixtures cover short touches, stationary holds,
scroll cancellation, horizontal motion, gaps and clock wrap. Net > Sent remains
available for reviewing send results without a hold.

The 0.15.1 app-only image (869,584 bytes) was subsequently installed on the
confirmed CYD after USB connectivity was restored. Written data verified, all
on-device boot fixtures passed, and encrypted bonded reconnection succeeded.
Saved send results, coverage tests and the antenna comparison restored without
storage errors. The host gesture fixtures also passed in GitHub Actions.
Physical scrolling and deliberate-hold feel await user confirmation.

## Readable conversations (0.16)

![CYD-rendered conversation with invented messages](docs/chat-preview.png)

Landscape conversations now use rounded bubbles: incoming messages left, your
messages right. Body text uses the larger 16-pixel font, with separate sender,
UTC time and compact send status. Scroll and the 0.7-second hold-for-details
remain; the last 80 messages are retained. Buffered strip drawing avoids clearing
the display during a drag. Common emoji labels render as small coloured icons
(smile, laugh, heart, thumbs-up, check, warning, SOS, hand/wave and cat). Other
Unicode still has readable fallbacks; this is not a full phone emoji font.
The raw received frames in the journal are unchanged.

A bubble's **Accepted** means local radio acceptance, **Repeated** means a
matching repeat was heard, and **Radio ACK** means recipient-radio receipt for
a direct message. None means someone read the message. Hold the bubble for
full details. Old sends without a saved result show **Unconfirmed**.

## Per-channel reception bot (0.16)

Open **Setup > Bots > channel**. Edit the location label (default Ramsbottom)
and explicitly enable that channel. Each channel has its own switch and label;
there is no universal enable. Settings bind to the companion radio and channel
key. Changing a key disables its bot. Location edits turn that channel's bot off
until you enable it again. Full CYD restarts turn all bots off; a BLE reconnect
retains the switches but discards pending replies and drains old messages first.

The first trigger is the complete message **test**, case-insensitive, allowing
surrounding whitespace. A name prefix supplied by MeshCore is required. Direct
messages, your own advertised name and messages such as 'testing', 'test please'
or a bot's own reply do not trigger it. Example:

    [bot] Seen in Ramsbottom; 2 hops; last-hop SNR 5.00 dB. RX only.

It responds on the incoming channel only. Hop count is the received flood path
count; a direct route/unknown path says 'hops unknown'. SNR belongs to that
received message's last radio hop, not the whole route. Legacy messages without
SNR say 'SNR unavailable'. Reserved bytes are not presented as RSSI. This follows
the [MeshCore companion message implementation](https://github.com/meshcore-dev/MeshCore/blob/main/examples/companion_radio/MyMesh.cpp).
A reply reports reception at this station; it does not establish that its own
reply reached the sender or guarantee general network coverage.

Replies wait a random 3–8 seconds and expire after 30 seconds if the radio is
busy. Across all enabled channels: at most one attempt per minute, six per
rolling hour and one per sender name per five minutes. The last 24 trigger
identities are remembered in RAM, ignoring changed reception metadata. Sender
names are not authenticated identities. Cancelled and uncertain attempts count
against limits and are not retried. A full restart resets the counters and
requires manually enabling the bot again. Old queued messages are ignored until
the companion reports its queue empty after enabling/reconnecting.

An automatic reply has its own frozen send record and does not use, erase or
send your draft. **Net > Sent** records its outcome. Turning a bot off cancels
its unsent reply; an already-issued radio request cannot be recalled. Browsing
settings, boot checks and storage fixtures do not transmit bot messages.

Developer checks: `tests/bot_rules.cpp` exercises trigger parsing, packed path
counts, metadata-independent duplicates, rate limits and timer wrap. Boot
fixtures also check per-channel isolation, backlog gating and separate draft
state. `BOTTEST` checks a reserved temporary file and restores settings in RAM;
`BOT?` prints counts only. `CHATPREVIEW` emits a RGB565 view of invented messages
through USB for rendering inspection; it does not export real conversations.

### 0.16 hardware verification

The app-only image (887,584 bytes; SHA-256
`711071d426b8c649eb48836f1de6d9033a52920b8c8be6125558421b91253a96`)
was installed with verified flash hashes. All boot fixtures passed on the CYD,
including per-channel bot gating and draft isolation. Static RAM is 46,324 bytes;
free heap at Ready was 184,952 bytes. The isolated bot-settings round-trip and
corruption checks passed. The preview above was rendered by the actual firmware
with invented messages and captured over USB; no private conversation was exported.

All channel bots were verified off, with no queued reply or consumed attempt.
The Heltec was unavailable to BLE after the restart, so reconnect was retrying.
A live incoming trigger/outgoing bot reply and a user check of the new layout
remain to be verified. No bot messages or discovery probes were transmitted as
part of these fixtures.

### 0.16.1 editor verification

The final installed build also adds the bot location editor's title and bounds
checks for editor titles. Boot now exercises that actual editor entry screen.
All boot fixtures, the isolated storage checks and the USB-rendered conversation
preview passed again. Bots remained off. The app image is 887,856 bytes with
SHA-256 `a5478c0a53b5b6f3c8a72f8ebeeb31b2882324eb237c8c69becad8aa67945cb9`.
The live BLE/RF limitation above remains.

### Compact bubble headers (0.16.2)

Time and outgoing send status now sit at the top right, on the sender-name row.
The bottom metadata row is removed, saving 13 pixels per bubble without reducing
body text size. Long names are shortened with an ellipsis to leave a clear gap
before the timestamp. Full names and send details remain in message details.
The user confirmed the 0.16.1 larger bubbles were clearer and scrolling smooth.

The 888,016-byte app image was installed with verified flash hashes (SHA-256
`f75a9dd84bfc01d963ff47d47c47fe710f134869ad50f825bdf6ef8351f6f9fc`).
The CYD subsequently reported ready and connected to the Heltec, confirming it
passed the startup checks including scrolling and buffered rendering. One
channel bot was enabled during the final read-only status check and was left
running. The full-frame USB preview could not be captured in that live session;
the image in the 0.16 section shows the earlier bottom-row layout.

## Editable offline bot commands (0.17)

Open **Setup > Bots > channel > Commands**. Each channel has independent switches
for the reception report, `help` and two custom text replies. The reception
keyword defaults to `test` and is editable. `help` is fixed and lists only
commands enabled in that channel. A custom reply has an editable keyword (up to
16 characters) and answer (up to 100 ASCII characters); outgoing replies include
`[bot]` so they cannot match another exact keyword. No variables or scripts are
executed. Commands match the complete trimmed message, ignoring case. Keywords
accept letters, numbers, hyphen and underscore and must be unique within their
channel; `help` is reserved. There are no aliases or arguments in this release.

Set a custom keyword and reply, enable that command, then return to the channel
screen and enable its bot. Editing settings or toggling a command stops that
channel's bot and cancels its unsent reply, allowing review before re-enabling.
Full CYD restarts still turn bots off. Existing reply delays, duplicate checks,
per-sender and overall limits apply to every command, including `help`.

Per-radio `.bot` settings now use checksummed atomic MPB2 records. MPB1 files
load with their saved locations and reception keywords defaulting to `test`;
`help` is enabled and custom commands start off. No active switch is restored
from disk. Isolated storage checks cover MPB2 replacement/corruption and MPB1
migration. Boot fixtures exercise channel isolation, mixed-case custom replies,
help generation, backlog suppression and draft isolation without RF sends.

This stage works offline. Wi-Fi setup and internet weather lookups are not yet
included; they need secure request handling, memory and BLE coexistence testing.

The 0.17.0 application (904,848 bytes, SHA-256
`100b4bf717a22db0580641ab9af17b9105ca76d7935ac7e575ec82cd4dff30ac`)
was installed with verified flash hashes. All boot fixtures passed and the CYD
reconnected to its bonded Heltec. Free heap before BLE was 174,768 bytes and
static RAM 56,492 bytes. The isolated bot-storage and legacy migration checks
passed on the live CYD; existing settings reported no storage failure. Human
validation of the editor and a real custom reply remain pending.

## Wi-Fi and weather (0.18)

**Setup > Wi-Fi** accepts a 2.4 GHz network name and password. The password is
masked and never printed to USB. The **123 / More / abc** key cycles additional
symbols. **Save + connect** stores credentials in the device's NVS preferences
and enables background reconnect after the companion is ready. **Turn Wi-Fi off**
keeps details; **Forget** removes them. These device-local credentials are not
repository files. This build does not enable flash encryption. The app only
uses Wi-Fi station mode, with no access point or general internet gateway.

**Setup > Bots > channel > Commands > Weather** enables weather for that channel
only. Its default is OFF. `wx` and `weather` use the channel's location label;
`wx Ramsbottom` accepts a UK place name (up to 32 ASCII characters), optionally
qualified by county. Ambiguous locations ask for more detail. Existing custom
`wx` or `weather` keywords must be renamed before enabling weather. Ordinary
keywords still match whole messages; weather alone accepts a location argument.
Help includes `wx` only where enabled. Enable the channel bot after configuring.

The **Check weather / Check here** buttons perform local lookups without radio
transmissions. A successful response uses Open-Meteo model-based current weather,
Celsius and mph, with the source time labelled `Z` (UTC) and provider attribution.
The geographic search is restricted to GB. Sources:
https://open-meteo.com/en/docs and https://open-meteo.com/en/docs/geocoding-api.
API usage is subject to the provider's terms, including its non-commercial tier.

HTTPS checks hostnames and certificate chains against the current provider roots, ISRG Root YE and Root YR.
It requires the terminal's trusted clock; certificate checks are never disabled.
The worker checks numeric types, units, bounds and source age (at most 90 minutes
old, allowing up to 30 minutes ahead for clock/model timing). Two fixed HTTPS
hosts are used; mesh messages cannot supply URLs. Responses are limited to 4 KB,
JSON nesting is bounded, and connection/handshake/read timeouts are finite.

A single background FreeRTOS worker handles web requests. UI, BLE polling and
journal writes remain on the main loop. No worker touches drafts, UI, NVS or
message history. Wi-Fi and BLE coexistence still needs live device testing under
load. Low memory yields an unavailable response, rather than starting a risky
lookup. Queued weather requests expire after 45 seconds and are never retried.
A generation check discards results for cancelled/disconnected bot requests.

Four weather results are cached in RAM only. Results fetched within 15 minutes
can be reused; during failure, older cached data can be used for up to six hours
from its source time. Every reused result explicitly says `CACHED` and gives its
source age in minutes. Nothing cached survives a full CYD power cycle. Without
usable cached data, an internet/service/clock/memory error is returned clearly.
All existing bot rate limits apply to weather and failure replies.

Bot settings use MPB3 (same bounded records, with a new weather bit); MPB1/MPB2
migrate with weather OFF. Tests cover MPB3 round trips, corruption and both older
formats. Pure weather checks cover command boundaries, URL encoding, bounds and
cache age. Boot checks additionally validate JSON nulls/units/stale data, UK
location parsing and cancellation. No test fixture sends RF or joins Wi-Fi.

The Wi-Fi build also stores contact data once, reconstructing the full companion
frame when editing or changing favourites. Route bytes, coordinates, timestamps
and names are preserved and checked by frame round-trip fixtures. A segmented
contact container avoids the temporary contiguous allocation that caused the
previous 128-to-256 vector growth failure. The list still holds all 256 contacts.

### 0.18 initial device verification

The corrected app image (1,477,856 bytes, SHA-256
`b613ee24c51bd0b3d23116b01621ba76bbcda85fc4266f4fe79fe8f52e1651cc`)
was installed with verified hashes. Boot checks passed, the bonded Heltec
reconnected and all 256 contacts loaded without the earlier allocation failure.
A subsequent status check showed 85,148 bytes free heap and a 73,716-byte largest
block with Wi-Fi off. Storage checks passed for current bot settings and both
older formats. Actual CYD Wi-Fi/HTTPS operation remains pending entry of the
owner's Wi-Fi details. Provider endpoints were also checked from the development
computer, which does not establish CYD network or BLE-coexistence success.

## Weather memory correction (0.18.1)

Wi-Fi settings remain in NVS across app-only uploads; no update erases or resets
those preferences. Wi-Fi startup now waits for the initial contact load and
retries a disconnected saved network every 30 seconds. TLS verification retains
hostname/date/chain checks and includes the provider's current ISRG roots from
https://letsencrypt.org/certificates/.

The 256-contact list and secure HTTP buffers cannot fit in RAM simultaneously
on this non-PSRAM CYD. For an uncached lookup the main loop writes a bounded,
checksummed, atomic temporary contact snapshot to local storage before releasing
its RAM. The list is restored on success or failure. A radio/reload generation
check prevents restoring old contacts into a new session. A failed snapshot stops
the lookup before contacts are cleared. A restart reloads contacts from the radio;
Wi-Fi credentials, messages, drafts and channel settings remain separate.

Contact browsing, edits and reloads pause during that request. Normal reception,
chat and drafts continue. Up to four new adverts are queued for replay; excess
adverts or route/deletion updates trigger an authoritative contact refresh.
Cached weather avoids this contact staging step. A round-trip fixture checks
all 256 contact frames and local flags; `WXSTORETEST` invokes it without RF sends.

Bluetooth notifications now queue pointers to owned, length-sized packets instead
of reserving 64 complete 260-byte frames. Capacity remains 64 notifications;
critical allocation/queue failures still force the existing reconnect path.
Packets are freed after dequeue, on rejection and when reconnect clears a queue.
Boot fixtures exercise FIFO contents, 1–256-byte frames, overflow, clearing and
heap recovery over repeated cycles. This releases roughly 16 KB while idle and
provides the contiguous memory required by the TLS buffers.

### 0.18.1 live verification

The final app (1,482,480 bytes; SHA-256
`0d76e6772b9cfcb55d42927b6e46b3fbd5a1abddb44656ea15f850f47a8b0d8a`)
was installed with verified flash hashes. Startup checks passed, saved Wi-Fi
reconnected without re-entering credentials, and the Heltec remained connected.
A real uncached Ramsbottom lookup completed with certificate verification enabled;
all 256 contacts were restored afterward. Working heap before the request was
91,120 bytes after parking contacts; the worker's minimum free stack was 2,032
bytes. After completion the device reported 48,240 bytes free heap and a
30,708-byte largest block. A repeat local check returned a correctly age-labelled
cached result, with all contacts present and both connections retained. The owner
confirmed weather was visible. A weather response over the mesh and extended
coexistence testing remain to be checked by the owner.

## Configurable bot reply interval (0.19)

**Setup > Bots > channel > Reply interval** cycles through Off, 5, 10, 15, 30
and 60 seconds. The default for new or migrated settings is 30 seconds. The
interval is measured from the app's last reply-send attempt for that channel;
there is no per-sender cooldown, cross-channel interval or hourly cap. All
commands in a channel share its interval. An interval-blocked request is ignored,
not queued for later. The setup screen shows the remaining wait when it happens.
Changing just the interval saves immediately and does not stop an enabled bot.

Duplicate protection only recognises the same incoming channel/message identity
(timestamp, sender and body), ignoring different SNR/path metadata. The last 24
accepted identities are remembered in RAM. A newly sent `test` with a new source
timestamp is a new request, even if its text and sender are identical. Off gives
fast testing with a 250–750 ms reply delay; other settings retain the 3–8 second
random delay. One reply/lookup can be pending at a time, and uncertain sends are
never automatically retried. Radio airtime constraints still apply independently.

MPB4 saves the interval per channel. MPB1/MPB2/MPB3 migrate without losing stored
keywords, replies, locations or weather switches, defaulting intervals to 30.
Wi-Fi credentials are unaffected. Tests cover interval boundaries, independent
channels, Off, more than six sends, timer wrap, genuine duplicate copies and new
timestamps. Boot UI fixtures exercise the visible blocked reason and rapid new
tests with Off; storage fixtures round-trip all six settings and migrate all
three older formats. Fixtures do not transmit RF.

Rapid bot replies can reuse their oldest live echo-tracking slot if all four
slots are occupied by bots. That older result is kept as tracking unavailable
(or unconfirmed if the radio had not accepted it). In-flight manually sent
messages are never displaced. Boot fixtures cover more than four rapid bot
requests and protection of four in-flight manual messages.

Bot-settings reads use a fallible allocation. The isolated storage test saves
its real RAM settings to a reserved backup file and restores them afterward,
using one decode buffer at a time so testing with Wi-Fi running does not need
three complete copies of all 40 channel configurations.

### 0.19 device verification

The final app (1,485,248 bytes; SHA-256
`6b9e7bda0c625429658b88b7b45a924b5581f4c61de74e8b73495ca04d088bcc`)
was installed with verified hashes. All startup fixtures passed, including
interval/deduplication admission, rapid bot tracking and manual-message protection.
The isolated settings/corruption/migration tests passed on the CYD. The bonded
Heltec reconnected, all 256 contacts loaded and Wi-Fi reconnected using its saved
credentials. The user confirmed that the interval control works and both rapid on-air test requests received replies.


## Checkbox bots and command aliases (0.20)

Setup > Bots now has a checkbox for each channel. Tap the checkbox to switch
that channel's bot on/off; tap its name to open its settings. The channel's
Commands screen contains one paged list, including Weather. Tick a command to
enable it, or tap its name for details and editable fields. Weather has a detail
screen with Wi-Fi and local lookup controls, rather than a separate command list.

Editing a keyword, reply, location or command checkbox keeps the channel bot's
master checkbox unchanged. An unsent pending reply for the edited channel is
cancelled so it cannot send obsolete content. Settings-save failures pause bots
and show an error. Full CYD restarts still leave channel masters off; saved
command selections and reply intervals are retained. Enable your chosen channel
after an update. New built-in commands are initially unchecked.

| Command | Accepted triggers | Reply |
| --- | --- | --- |
| Reception test | `test`, `testing` by default; editable | Place label, received hop count and last-hop SNR when supplied |
| Help | `help`, `commands` | Enabled commands for this channel |
| Info / custom reply 1 | Editable; new configurations start with `info,about` | Your saved text, up to 100 characters |
| Custom reply 2 | Editable | A second saved reply, such as meeting instructions |
| Weather | `wx`, `weather`, optionally followed by a UK place | Open-Meteo data via saved Wi-Fi, or labelled cached data |
| Ping | `ping` | `[bot] pong` |
| Pong | `pong` | `[bot] ping` |
| Status | `status` | Last available Heltec battery reading and CYD uptime; repeater reach remains unconfirmed |
| Battery | `battery`, `batt` | Last available Heltec battery voltage, or unavailable |
| Uptime | `uptime` | Time since CYD restart, in minutes |
| Version | `version`, `ver` | Mesh Pilot version |

All commands ignore case and allow one optional `!` prefix. `Test`, `TESTING`,
`!test` and `!Testing` work with the default reception aliases. `!wx Ramsbottom`
also works. Editable aliases are comma-separated, with a combined 16-character
limit per field: for example `test,testing` or `info,about`. Matching uses the
complete command; `contest` and `testing antenna` will not accidentally trigger
`test`. Aliases already assigned to another command cannot be newly assigned.
Existing custom names retain priority over newly added built-ins; enabling a
conflicting built-in is refused with a visible explanation. Bot replies start
with `[bot]`, preventing their own `pong` text from matching a `pong` request.

Old custom replies are preserved, including empty slots. To use Info on an
existing configuration, edit that custom slot's triggers and reply yourself.
The 30-second default and configurable Off/5/10/15/30/60-second interval remain
per channel. Genuine repeat-copy protection is unchanged; fresh messages with
new timestamps can receive new replies. Only incoming messages from another
radio trigger bots. Old queued history is drained before an enabled bot starts.

MPB5 stores the expanded command-switch mask without expanding alias/reply
buffers. Readers migrate MPB1–MPB4, keeping locations, custom replies, weather
selection and saved intervals. Old `test` gains the `testing` alias unless that
word already belongs to a custom reply. Wi-Fi preferences, bonds, channels,
message history and drafts are outside this settings file and are not erased.

Checks cover complete-command boundaries, case, optional prefixes, aliases,
independent enable masks, each new offline reply, unchanged manual-send
protection, and keeping an enabled master on after editing. Isolated device
storage fixtures cover the new high command bits, corruption rejection, all
intervals, migration from all four earlier formats, and restoration of the
real settings. They do not transmit RF.

The isolated settings check compares stored fields rather than compiler alignment
bytes. It reserves its decode buffer before changing the fixture state and reuses
that buffer for restoration, avoiding a new large allocation during Wi-Fi work.


### 0.20 device verification

The final app (1,492,032 bytes; SHA-256
`ced10ddf76754654f6369f0ed7dc192c8bb972b933a638fe367b3544a4eae03f`)
was installed app-only at 0x10000 with its flash hash verified. All startup
fixtures passed. The isolated settings/corruption/migration fixtures passed
twice while Wi-Fi was connected, restoring the real configuration each time.
The bonded Heltec reconnected without a PIN, all 256 contacts loaded, saved
Wi-Fi reconnected, and bot settings reported no storage failure. No RF test
messages were sent. Physical checkbox interaction and on-air replies for the
new commands await the user's return with the second radio.


## Quoted channel replies (0.21)

Hold a channel message still for about 0.7 seconds, release to open Message
details, then tap **Reply**. The keyboard opens in that same channel with a short
sender/excerpt quote above the typing area. Type your reply and press **Send**.
**Remove** removes the quote while keeping your typed answer. Replying to another
message replaces the old quote and keeps your answer. Both incoming and your own
channel messages can be quoted; your own messages use the radio's advertised
name. The action does not open a private conversation.

On the mesh this is ordinary readable text, for example:

```text
> Alice: Meet at the gate
On my way
```

The quote uses at most 46 ASCII characters, including its line break, and shares
the existing 120-character allowance with the answer. Long names/excerpts are
shortened with `...`. Sending a quote with no answer is blocked. Delete stops
at the quote boundary; use Remove to discard the quote itself. An existing
answer in the same channel is retained. An open draft for a different channel
or a private recipient is left untouched, with an explanation on screen. A
draft that would exceed 120 characters is also left unchanged.

The complete quote and answer are saved using the existing checksummed draft
format and are frozen into the existing send tracker when Send is pressed.
Channel-key validation still applies on restore. No automatic send or resend is
introduced. Received/journal text now preserves line breaks, while labels and
headers continue to flatten control characters. Quotes appear in a distinct
colour with a vertical accent inside message bubbles, and scrolling still uses
buffered display strips. The hold-versus-scroll gesture is unchanged.

Checks cover quote formatting, whitespace, clipping, nested-quote replacement,
120-character boundaries, quote-only prevention, newline decoding, channel
selection and preserving unrelated drafts. Existing storage fixtures now round
trip and restore a quote with a line break. Pixel checks compare full and strip
rendering for quoted bubbles as well as the existing emoji samples. The USB
preview uses only invented messages and a small strip buffer. No RF messages
are transmitted by these checks.


![Invented messages demonstrating a quoted reply](docs/quoted-reply-preview.png)

### 0.21 device verification

The final app (1,500,656 bytes; SHA-256
`61396c924b7dbdc97d32caac4d68b304db75b16cbcd535ebf15606c915faf944`)
was installed app-only with a verified flash hash. Startup fixtures passed,
including channel/draft isolation and quoted-bubble strip rendering. The real
LittleFS draft storage/restore fixtures passed with a multiline quoted reply.
The bonded Heltec and saved Wi-Fi reconnected, and all 256 contacts loaded.
The image above was captured from the CYD's renderer using invented messages;
no real message content was exported and no RF test messages were sent. The user
confirmed that quoted replying works. On-air reception was not independently
verified; the reported button-activation difficulty prompted the 0.21.1 patch.


## More forgiving button presses (0.21.1)

Message details now has a **Reply in channel** button measuring 198 x 36 pixels,
with a small surrounding touch allowance. **All sends** moves to the top-right;
Back stays at the bottom-left. The channel quote/reply behavior is unchanged.

Button presses now collect five calibrated coordinate readings spaced 4 ms
apart. At least three must agree within 8 pixels of the median in both axes.
Transient first-contact outliers are rejected; an unsettled contact can be
sampled again while the stylus is still down, rather than being immediately
latched as a missed press. The existing press latch remains in use after a
button event. Calibration and the touch-controller pressure threshold are not
changed, and touch coordinates are never logged.

The chat drag handler still runs first and retains its existing movement and
700 ms hold thresholds, so scrolling does not use the button sampler. The
screen-wake tap also retains its existing behavior. Startup and CI fixtures
exercise stable readings, first-contact outliers, insufficient contact, moving
strokes and coordinate pairs that must not form a false button target.


### 0.21.1 device verification

The final app (1,501,520 bytes; SHA-256
`f5b44f80321eb791042749c0685d28b2a6b4e99c1feb45ee00ab26e7a51fe216`)
was installed app-only with its flash hash verified. All startup fixtures passed,
including the new touch-cluster cases and existing hold/scroll checks. The bonded
Heltec and saved Wi-Fi reconnected and all 256 contacts loaded. No RF test
messages were sent. Physical verification of Reply/keyboard responsiveness
remains pending.


## ESP32-035 3.5-inch support (0.22)

The `esp32_035` build supports the ST7796/XPT2046 resistive-touch ESP32-035.
The established interface fills the 480 x 320 landscape panel: graphics, text,
icons and message strips scale together from the logical 320 x 240 layout.
Touch calibration maps the three on-screen targets back to that logical space,
so existing button areas and hold/drag gestures stay consistent.

The display and touch controller share the TFT library's HSPI instance on
MOSI 13, MISO 12 and SCLK 14, with separate CS pins 15 and 33. Backlight PWM
uses GPIO 27. The original E32R28T build retains its original display driver,
backlight pin and separate touch bus. Hardware references:
[ESP32-035 board guide](https://github.com/Novice130/ESP32-035-CYD-3.5-display),
[Sunton board definition](https://github.com/rzeldent/platformio-espressif32-sunton/blob/main/esp32-3248S035R.json).

Build the appropriate target on Windows:

```powershell
.\build.ps1 -Board esp32_035
.\build.ps1 -Board e32r28t
```

Add `-Upload` to install that target over USB. The default remains `e32r28t` for
existing 2.8-inch users; choose `esp32_035` explicitly for the larger board.
On other systems use `pio run -e esp32_035` or `pio run -e e32r28t`. CI builds
both targets and saves separate artifacts. A first installation needs matching
bootloader/partitions and the app; subsequent app-only updates at 0x10000 retain
Mesh Pilot calibration, bonds, preferences and journals.

Rendering uses text tiles of at most eight logical rows and a 480-pixel output
row, alongside the existing chat strips. A full 480 x 320 framebuffer is not
allocated. A native-coordinate scope prevents the TFT library's virtual drawing
callbacks from scaling already-scaled shapes a second time. Scope nesting and
restoration, display boundaries, negative clipping edges and pixel coverage are
checked at startup and in host tests. The 2.8-inch path uses native drawing.

### 0.22 device verification

The final ESP32-035 app is 1,507,312 bytes; SHA-256:
`1ee8af2520a4ee2f0e0a320ec1a8106eed5c9c3cbab519e9cf61e4ae67d365ae`.
The connected 3.5-inch board received a fresh full installation as requested,
without backing up its previous firmware. A subsequent app-only correction
kept the newly completed calibration and Heltec pairing. Startup checks passed,
all 256 contacts loaded, and the user confirmed calibration, connection and
correctly aligned channel backgrounds. The original 2.8-inch hardware was not
flashed. Both board configurations compiled locally; CI also checks both targets.
No automated RF test messages were sent.


## Local radio activity, watched nodes and navigation (0.23)

Four bottom tabs lead to **Chats**, **Activity**, **Watch** and **Tools**.
Tools groups Connection, Coverage (including antenna comparisons), Contacts,
Channels, Bots and Setup. Chats keeps Inbox, Contacts and channel paging.
On Chats and Tools, Heltec and Wi-Fi indicators are separate. Conversations
retain their bubbles, scrolling, quoting and temporary send feedback.

Activity is a passive feed of the latest 32 raw RX notifications from the
connected Heltec, in memory for this Bluetooth session. It shows packet type,
RSSI, SNR and age. Filter All/Text/Adverts/Other, pause the visible list, browse
Older/Newer, or tap a row for the packet's encoded route IDs. Reception continues
while paused; the bounded buffer can replace old entries. A detail view copies
the selected metadata so later packets cannot change it. Unknown versions or
invalid lengths are labelled without interpreting their routes. For flood packets,
the path contains accumulated hashes; direct packets contain a remaining route,
which must not be mistaken for hops travelled. Short hashes do not prove identity.
The view does not decrypt text or fetch internet observer traffic.

Watch uses the favourites already saved on the Heltec. Choose **All nodes**,
select a saved node and tap **Fave** to add it. Recently heard adverts sort first;
others say reach is unknown. Tap a watched node for the existing detail, status,
path and messaging tools. A heard advert is historical evidence, not an online
indicator. Watching sends no probes and does not change repeater behaviour.

For a new outgoing channel message, open its details (hold still, then release)
and tap **RF**. Matching encrypted payloads record additional received copies
after the first confirmation, with first-repeat delay and up to four last-relay
hash IDs, best local RSSI/SNR per ID and the latest flood path length for that ID.
Signal maxima can come from different copies. Hashes can collide; copy counts
and distinct hashes must not be presented as distinct verified repeaters or
recipient delivery. Collection lasts while that original tracker is retained
(up to three minutes; a subsequent send may reuse it earlier). Direct messages
retain their recipient ACK reports.

The latest 16 channel-repeat reports are saved per Heltec in a separate bounded,
checksummed `.rf` file, written via a temporary file and atomic rename. It contains
no channel keys or message text. Existing journals, send results, settings,
calibration, BLE bonds and Wi-Fi credentials keep their formats. The newest
unsaved readings may be lost if power is removed before the next three-second
save. A save failure is shown on the RF detail screen.

Everything above works with Wi-Fi off. Weather still needs internet and retains
its existing cache behaviour. This update adds no map, online feed, remote
administration or scheduled RF transmissions.

Validation includes boot fixtures for packet parsing, bounded history, repeat
aggregation/serialization and tab/filter/detail/watch navigation. The new host
test runs in both firmware build jobs. **PILOTTEST** checks an isolated invented
report file and corruption detection; **PILOT?** prints only counts, storage state
and memory use. Neither diagnostic sends RF packets.


### 0.23 validation

Both board configurations compiled locally. The ESP32-035 update was installed
app-only, with its flash hash verified, retaining the existing calibrated touch
and bonded radio. Startup parsing/navigation/gesture fixtures passed; the
Heltec reconnected with Wi-Fi disabled and all 256 contacts loaded. Isolated
reception-file round-trip/corruption checks and existing read-marker/draft
storage checks passed. No automated RF test messages were sent. New live RF
reports still need a real matching repeat; visual/touch feedback from the user
is pending.


## Sharper 3.5-inch text and reduced redraws (0.24)

The ESP32-035 now rasterises text at the physical panel resolution instead of
stretching the smaller screen's letter bitmaps. Main text uses the FreeSans
12-point glyphs bundled with TFT_eSPI; compact text uses its native 16-pixel
font. Touch positions and button geometry remain unchanged. Chat bubbles and
icons are drawn in small native-resolution bands, with the absolute vertical
origin preserved across band boundaries. No full-screen framebuffer or PSRAM
is required. The original 2.8-inch target retains its existing fonts.

Message composition and all shared text editors (including Wi-Fi and bot fields)
now redraw only the buffered input region as characters are added or deleted.
The keyboard is repainted when its case/symbol layout changes. Unchanged footer
text is left alone. A changed destination, quote layout or screen entry still
rebuilds the appropriate screen. Wi-Fi passwords remain masked, and editing
never sends a message automatically.

Startup shows a steady Starting screen while internal fixtures run with panel
output suspended. Failures become visible after output resumes; checks remain
enabled. Later Bluetooth connection stages update their heading and status area
without repeatedly clearing the whole screen. Existing calibration, credentials,
BLE bonds, journals, bots and radio settings retain their formats.

Device fixtures check that repeated typing, deleting, spacing and keyboard-mode
changes do not request full-screen clears, including the password editor. They
also compare native chat strips pixel-for-pixel against a larger off-screen
reference (including quotes and icons), and check that startup tests leave the
visible startup screen untouched. The USB CHATPREVIEW diagnostic still uses
invented messages only; on the 3.5-inch target it now exports native pixels.


Native-resolution sample, rendered by the ESP32-035 using invented messages
(no private history or RF transmission):

![Native chat text sample](docs/chat-native-024-preview.png)

### 0.24 validation

The connected ESP32-035 passed the input repaint and native-band pixel
comparisons, followed by the existing protocol, storage-independent, touch,
scroll, delivery, discovery and bot startup fixtures. It reconnected through its
saved Bluetooth bond, with all 256 contacts loaded. The reference comparison
uses bounded 32-row windows to fit this board's internal RAM. The user confirmed
steady typing and clearer text after installation. Updates were
app-only; no calibration, pairing, Wi-Fi or journal erase was performed.


## Consistent bot command editor (0.25)

**Tools > Bots > channel name > Commands > command name** opens the same editor
for every command, including Weather. The checkbox enables it; **Triggers**
changes its aliases; **Reply settings** opens the reply editor and channel-place
setting; **Preview** shows an example without internet or radio activity.
**Defaults** requires a second tap within eight seconds, resets only that
command's trigger/reply wording, and retains its enable switch.

Trigger lists allow 48 characters in total, with individual words up to 16
characters, separated by commas. Commands ignore case and accept one optional
`!` prefix. Duplicate words and aliases belonging to another command are rejected.
Weather accepts a place after any of its configured aliases, such as
`forecast Ramsbottom`; editing its aliases does not change the data source.

Replies can contain `{location}`, `{sender}`, `{hops}`, `{snr}`, `{battery}`,
`{uptime}`, `{version}`, `{commands}` and `{default}`. The last inserts that
command's automatic report. Weather templates must retain `{weather}` or
`{default}` so the report still includes source, observation time, cache labels
and errors. Unknown or unclosed variables are rejected. Plain replies such as
`pong` need no variables. The template editor's **123 > More** keyboard provides
braces. Location is shared by the commands on that channel.

Templates are at most 100 characters. A complete expanded reply, including its
`[bot] ` prefix, must fit 120 bytes. Oversized local-command replies are not sent;
Weather falls back to its complete normal report if extra wording would overflow.
Previews use labelled example reception/weather data, not a real observation.
They do not change the channel's enable switch or dispatch a transmission.

Existing MPB1-MPB5 channel bot settings still load in their original format.
New command overrides live in separate bounded, checksummed files per radio and
channel, tied to a fingerprint of that channel's key. Only one channel's override
set is cached in RAM, avoiding forty large template arrays on a board without
PSRAM. Writes use a temporary file and rename. Read/save errors pause the affected
channel rather than transmitting with uncertain settings. Old custom replies,
intervals, Wi-Fi preferences, calibration and pairing are not erased. Editing
cancels only that channel's unsent queued reply. Bot channel masters retain the
existing session-only behaviour: they start off after a complete restart.

Boot fixtures exercise renamed triggers, collisions, template expansion,
weather preservation, channel isolation and the shared reply/preview screens.
The new host test covers aliases, whole-command matching, variable validation,
nonrecursive expansion and payload limits. **BOTEDITTEST** performs isolated
on-device command-file round-trip, key-binding and corruption checks, without
reading out private settings or sending RF traffic. Existing **BOTTEST** still
checks the MPB1-MPB5 readers and saved intervals.

The conversation scroll button now reads **Latest**; while reading older text,
new arrivals change it to **New messages**.


### 0.25 device validation

The ESP32-035 update was installed app-only with its flash hash verified. Startup
checks passed, including the editor's trigger/template/preview fixtures. Isolated
new command-file binding, round-trip and corruption checks passed, as did the
existing MPB1-MPB5 migration checks. The user confirmed that editing and preview
work. Commands has also moved from the header to a full-width row in the channel
bot options, alongside Location, Enable and Reply interval; its navigation is
covered by a startup fixture. No automated RF test messages were transmitted.


## Persistent channel bots and repeater tools (0.26)

Channel master enables now persist per radio and slot, bound to the channel key.
MPB6 retains MPB5's bounded file size and uses a previously unused flags bit for
saved intent. MPB1-MPB5 readers remain supported; these versions never recorded
master enables, so users must enable desired channels once after upgrading.
Startup drains stored incoming messages before enabling automatic responses.
Read/write failures pause bots. BOTTEST covers all 40 saved master states,
legacy migration, corruption rejection and restoration of the original file.

Incoming messages update native-resolution conversation strips and changed
channel rows without clearing the frame. Even arrivals in other conversations
rebuild message indices because the global 80-record limit can evict an entry.
Automatic battery readings update only Setup's three information rows. Boot
fixtures check these paths, unrelated-message eviction and full-clear counts.
These drawing changes are separate from the USB power-related pulsing report.

A saved repeater now offers Tools: Health report, Neighbours and Trace saved
route. Health decodes the 24-byte base status and optional counters through the
56-byte current report, preserving not-reported fields. Neighbours requests four
entries at a time with eight-byte key prefixes, age and quarter-dB SNR. Trace
visits the saved outbound relay hashes, target, then reverse relays; the Heltec
hears the final broadcast without an extra self hash. Only one-/two-byte routes
are supported. Tags, trace nonce, expected path and exact lengths are validated.
The existing status/path handler cannot complete an unrelated advanced request.
Radio-estimated timeouts are capped without integer overflow. No retries,
polling, remote logins or admin changes are automatic. Reports can be unavailable
on older firmware or because of permissions; live RF requires a reachable node.

Protocol references: [MeshCore companion firmware](https://github.com/meshcore-dev/MeshCore/blob/main/examples/companion_radio/MyMesh.cpp),
[repeater firmware](https://github.com/meshcore-dev/MeshCore/blob/main/examples/simple_repeater/MyMesh.cpp),
and [MeshCore Python trace commands](https://github.com/meshcore-dev/meshcore_py/blob/main/src/meshcore/commands/messaging.py).
The implementation is original Mesh Pilot code.

Common Latin-1 accented message letters use existing native ASCII glyphs with
small drawn diacritics. Layout measures and wraps complete UTF-8 characters,
separately from internal icon markers. More common emoji have semantic icons or
labels; arbitrary languages and every Unicode emoji are not bundled. Raw journal
bytes are unchanged. Band-reference fixtures include accents mixed with icons
and quotations. This keeps the renderer bounded on ESP32 boards without PSRAM.

The current user guide replaces accumulated, contradictory bot setup directions
with the actual menus, saved state, command editor, weather and offline behavior.

Validation: both board builds pass locally. The ESP32-035 was updated at the
application offset only; startup fixtures passed and its saved BLE bond and
Wi-Fi reconnected. Invented BOTTEST and BOTEDITTEST storage fixtures passed;
no RF diagnostic requests were sent automatically. Live repeater reports and
physical bot power-cycle confirmation remain user checks.


## Readable emoji handling (0.26.1)

An initial set of 43 small drawn symbols covers common faces, gestures, hearts,
weather, home, alerts and other frequently used emoji; several Unicode variants
share a design. No downloaded emoji bitmap/font pack or large RAM image table
is used. Unsupported emoji disappear by default. Tools > Setup > Text offers a
saved Hide unsupported emoji checkbox; unchecking it shows descriptive labels,
never Unicode debugging codes. Emoji decorations are omitted from sender labels.

Incoming message text stays as raw UTF-8 in RAM until its sender/body boundary
is identified. Converting decorative names before finding that boundary could
expand a valid name beyond the old length check and put the entire prefix in
the message. The new path splits first and converts afterwards. Journal bytes
are unchanged, so retained messages benefit when reloaded. Quotes omit emojis;
ordinary name text and @mentions remain. Unsupported non-emoji scripts still
need a font and use [character] as a bounded fallback.

Checks cover a decorated sender whose replacement text would exceed 64 bytes,
emoji hiding/labels, keycaps, settings toggles, and strip rendering of the new
symbols. No message or RF request is sent by these fixtures.


## Offline tools and channel alerts (0.27)

Tools has a second page with Alerts, Quick texts, History and Help. Alerts are
per-radio/per-channel-key and initially disabled. A saved 25-byte record per
slot stores enable, arming sequence and acknowledgement watermark. Pending
counts/latest offsets reconstruct by replaying the append-only journal. Thus a
notice survives restart and eviction from the 80-message RAM timeline without
keeping a second message database. Explicit Seen persists atomically; save
failures keep the notice pending. Channel replacement boundaries clear old
pending state, and a key mismatch prevents old settings applying to a new group.

A slow border highlights pending alerts; it does not pulse PWM/backlight.
Popups defer during editing, pairing and active test screens, require idle touch
and ignore immediate taps after appearing. Later leaves the notice pending;
View protects other drafts. Seen is a local alert acknowledgement, separate from
message read markers and RF delivery. Pending alerts keep the screen awake.

Eight editable 120-character quick texts are stored per radio in MPQ1 files.
Use appends to the current draft within its existing 120-byte limit and never
sends. Existing text and quotes survive failed insertion. History scans a
snapshot of the existing journal eight records per loop, keeping only 24 bounded
hits. Case-insensitive text/sender search and channel/DM filters work offline.
Replacement boundaries discard obsolete channel hits; opening a saved message
revalidates its boundary and parses the original frame without mutating the
live timeline. Long messages have readable paged text. Replies retain the
existing destination/draft checks. Seven embedded help pages need no network.

Portable rule fixtures cover append bounds, saved frame decoding, alert arming,
deduplication and acknowledgement. Startup fixtures check quick text/draft
preservation, help screens and local-only alert controls. EXTRATEST uses isolated
invented files to test maximum-size phrases, alert settings, corruption, searches
past 80 retained messages, channel boundaries, filters and truncated journals.
No RF dispatcher is invoked by the fixtures. Physical controls and live alert
arrival behavior still need user review.


## Heltec setup and remote management (0.28)

Tools > More now includes Heltec and Repeaters. Local setup covers identity,
fixed position/sharing, radio parameters, power, path hashes and a new BLE PIN.
Self/device-info snapshots are read over BLE. Validated setters freeze one
command and read back relevant fields before reporting verified success. PINs
are write-only and report radio acceptance. Other-parameter writes preserve
manual-contact, telemetry and multi-ACK fields in the protocol's actual order.
Radio edits preserve companion repeat mode. No automatic setting changes or
write retries occur. Read/write timeouts reconnect without replaying the write.

Repeater management adds password login, session resume/end, available telemetry,
access-list reads, and a manually confirmed remote command console. A library
prepares common identity, radio, routing, region, permissions, password, owner,
clock and system operations; arbitrary remote-supported commands can be typed
within the 120-byte bound. This gives access to firmware-supported management,
not to serial-only functions or permissions the user does not have. The console
retains six bounded RAM replies; typed CLI data is excluded from normal chat
journals. Known legacy repeater CLI replies are also handled separately.
Passwords are not persisted. Login prefix, binary response tag and target/radio
are checked; one remote transaction is allowed at a time. No-reply means
unconfirmed, particularly for commands such as reboot which may send no reply.

The original Cayenne-LPP decoder supports common scalar, vector, colour and GPS
fields, including signed MeshCore voltage/current conventions. Unknown/truncated
readings leave an explicitly partial report. Large integer readings retain their
raw value rather than rounding an epoch/frequency through a float. Cache pages
are snapshots without automatic RF polling.

Protocol references: [MeshCore companion firmware](https://github.com/meshcore-dev/MeshCore/blob/main/examples/companion_radio/MyMesh.cpp),
[remote CLI reference](https://github.com/meshcore-dev/MeshCore/blob/main/docs/cli_commands.md),
[official Python packet definitions](https://github.com/meshcore-dev/meshcore_py/blob/main/src/meshcore/packets.py),
and [Cayenne-LPP wire definitions](https://github.com/ElectronicCats/CayenneLPP/blob/master/src/CayenneLPP.h).
No external UI or implementation was copied. Embedded help now has nine pages.

Portable and boot fixtures exercise settings bounds, signed telemetry, malformed
readings, setter layouts, invalid PINs, fake login/CLI replies, target isolation
and navigation without invoking the RF dispatcher. Live configuration writes
and repeater login require manual review; automatic device verification reads
settings without changing them.


## Weather memory headroom (0.28.1)

Quick-text and archive-hit caches allocate on demand and release on leaving their
screens. During an uncached HTTPS weather request, contacts and the chat RAM
cache temporarily yield memory. Original message bytes already reside in the
journal; polling continues to save incoming frames there. Incoming sequence and
unread counters continue, channel alerts still observe arrivals, and the cache
reconstructs after the request. A separately retained frame protects a failed
journal write during the pause. An active draft is kept and Send asks the user
to try shortly rather than silently queuing a deferred transmission. Chat scroll
anchors are restored when the same conversation remains open.

The weather worker uses an 8 KB stack and a pinned ESP_SSLClient/BearSSL client
with one shared full-size TLS record buffer. TLS 1.2, certificate-chain, hostname
and clock validation stay enabled. Only the two Open-Meteo hosts are accepted;
redirects and compressed responses are rejected. A bounded HTTP decoder handles
fixed-length, chunked and connection-close JSON responses up to 4 KB. The
WXHISTORYTEST fixture uses invented channel/direct records, an arrival during
parking and an unsaved frame to check restoration without RF transmissions.

Validation on the 3.5-inch CYD: boot and storage fixtures passed, settings were
read from the paired Heltec without writes, and a fresh Ramsbottom weather lookup
completed with all 256 contacts loaded. Bluetooth stayed linked; contacts, unread
counts and history returned after the lookup. The measured weather task stack
headroom was 1,336 bytes. Both display targets built successfully.

Remaining larger additions include maps/GPS UI, room-server conversations,
QR/configuration import/export, SD/browser archive access, network-wide internet
feeds and a phone-handoff mode. These are separate future work; the current
release's messaging, offline tools and management controls do not require an
internet feed.

## More compact conversations (0.28.2)

Channel, direct-chat and inbox timelines now use smaller native chat text on the
3.5-inch display, tighter bubble spacing and a 144-row conversation viewport
(previously 128). The 2.8-inch build retains its readable bitmap glyphs with
tighter line spacing. Latest, Write/Channels and Back use smaller labels and
21-row button backgrounds, with separate padded touch targets. Scroll and
long-hold message details keep their existing behaviour. Other setup pages,
keyboard text and saved-message detail text keep their existing size.
