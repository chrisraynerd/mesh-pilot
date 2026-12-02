# Mesh Pilot user guide

Current for **0.27.0**. Mesh Pilot uses the display for reading, typing and tools;
your Heltec provides the MeshCore radio. Internet is optional. Messaging,
contacts, channels, discovery, coverage tests and offline bots work without it.
Weather needs internet or an explicitly labelled cached report.

## Connect

On a new display, hold each of the three calibration crosses, releasing between
taps. Keep the Heltec powered and disconnect the phone app. Find your radio,
enter its six-digit Bluetooth PIN on the display, then connect. Pairing and
calibration survive updates. With **Auto link** on, restarts and dropped links
reconnect automatically. No message or draft is automatically resent.

The 3.5-inch ESP32-035 uses `esp32_035` firmware; the 2.8-inch LCDWiki uses
`e32r28t`. Install the matching build. Normal app-only updates keep saved data.

## Find your way around

The bottom tabs are **Chats**, **Activity**, **Watch** and **Tools**.

- **Chats** lists channels and the private Inbox. Numbers indicate unread messages.
- **Activity** shows the latest 32 packets heard by your Heltec in this Bluetooth
  session. Filter or pause the list and tap a packet for signal/route details.
  This screen listens passively and sends nothing.
- **Watch** lists saved favourites. **All nodes > node > Fave** changes favourites
  on the Heltec. A saved name or a heard advert does not prove a working link.
- **Tools** opens Connection, Coverage, Contacts, Channels, Bots and Setup.

## Read, write and reply

Open a channel and tap **Write**. **ABC** changes case, **123** selects numbers
and symbols. Messages allow 120 ASCII characters including any quote.
For a private message, use **Tools > Contacts > person > Message > Write**.

Received and outgoing messages have separate bubbles. Time and outgoing status
sit beside the sender. Displayed times are UTC. Common accented Latin letters
appear in the larger message text; small labels use plain-letter equivalents.
Common emoji have coloured symbols. Unsupported emojis are hidden by default;
**Tools > Setup > Text > Hide unsupported emoji** can be unticked to show readable
labels instead. Emoji decorations are omitted from the small sender-name line.
Unsupported non-emoji letters use `[character]`. Original journal bytes are preserved.

Drag down to read older messages and up toward newer ones. **Latest** returns to
the bottom. New messages follow automatically while you are at the bottom;
otherwise **New messages** lets you jump down when ready. The timeline retains
the latest 80 messages across all conversations, rather than 80 per channel.

To inspect a message, hold still for about 0.7 seconds and release. Dragging
scrolls; a short tap does nothing. On a channel message's details, **Reply**
quotes the sender and a short excerpt into the channel. **Remove** removes that
quote without removing your typed reply. Quoting does not send privately.

An unsent draft saves after about two seconds without editing. After a restart,
review it and tap Send yourself. There is one active draft per radio; changing
recipient clears it. Channel drafts restore only when the channel key matches.

## Understand send results

The bottom notice is temporary; **Tools > Connection > Sent** keeps recent
outcomes. Message details also show recorded results.

| Result | Meaning |
| --- | --- |
| Radio accepted | The Heltec accepted the command. Remote reception is unconfirmed. |
| Repeat heard / Repeated | A relayed copy was heard. This does not confirm a particular person's reception. |
| Delivered / Radio ACK | A matching acknowledgement from the recipient radio for a direct message. It is not a read receipt. |
| No repeat / No ACK / Unconfirmed | No confirmation was heard within the tracking window. Delivery may still have happened. |
| Rejected | The radio rejected the request. |

For a recent outgoing channel message, hold and release, then choose **RF** to
see recorded repeat copies, delay, signal and short relay IDs. The latest 16
reports persist locally. Short route IDs can collide and do not prove identity.

## Contacts and channels

**Tools > Contacts** offers search, type/favourite filters and contact details.
Use **Load** to refresh from the Heltec. **Watch > All nodes** includes repeaters
and other node types. Newly heard discoveries need **Edit > Save** before tools
that require a saved contact. Contact editing supports name/type, public-key
entry for a new contact, route reset and removal.

**Tools > Channels** edits the Heltec's slots. Select an empty slot to add one.
A **#channel** derives its key from its exact name, so anyone knowing that name
can join. A shared-key channel uses the same private key on each device. Save
writes to the Heltec and verifies the slot. Remove and overwrite confirmations
require a deliberate second tap. Changing a channel key invalidates its old
bot binding and draft; enable its bot again only after reviewing the new channel.

## Check radio coverage

**Tools > Connection** separates Bluetooth status, heard traffic and confirmed
remote replies. **Stats** reads your Heltec's local counters. These readings
alone do not establish a usable mesh path.

**Discover > Discover nearby > Scan** sends one direct discovery request and
listens for 30 seconds. A reply confirms a direct two-way link at that moment.
No replies means unconfirmed; some repeaters do not support or allow discovery.
It does not check onward coverage.

**Discover > Flood advert > Send flood advert** announces your Heltec's identity
for other nodes to learn. Repeaters may relay it. It asks for no reply and
cannot confirm reachability. These actions have a one-minute retry pause.

Select a saved repeater in **Watch > All nodes**, then tap **Tools**:

- **Health report > Refresh** sends one status request. Pages show battery,
  uptime, queue, signal, traffic/airtime and available error/duplicate counters.
  Missing fields say not reported. Signal values belong to the repeater.
- **Neighbours > Load** requests four neighbours heard by that repeater. Prev
  and Next request other pages. The list is its snapshot of heard adverts,
  not a list of every reachable radio. Matching eight-byte key prefixes can
  show saved names; unknown/ambiguous IDs stay labelled.
- **Trace saved route > Run** sends one trace along the saved outbound route,
  the selected repeater and the reversed route. Pages show per-link SNR and
  the final link to your Heltec. Use **Find path**, then reload contacts when
  prompted, if no current route is saved. One- and two-byte route hashes are
  supported; three-byte paths are rejected rather than guessed.

Opening reports does not transmit. Refresh/Load/Run does. Firmware support and
remote permissions vary; a timeout proves neither that the repeater is offline
nor that the radio sent nothing. Requests are never automatically retried.

## Keep field notes and compare antennas

**Tools > Coverage > New test**: name the place, then **Start test**. After 30
seconds the notebook saves replies or an inconclusive result. It keeps 12 tests.
Tap a saved test and a repeater for readings. **Again** prepares another test;
it does not start until requested.

**Coverage > Antennas > New**: set a place, antenna A/B labels and a target
repeater. Create the comparison, then **Run stage > Run this stage** with A
fitted. Each stage sends three requests at least a minute apart; allow about
2 minutes 30 seconds. Use Next stage for B, then A again. Stop or Back prevents
further scheduled samples; restarting never resumes a batch automatically.

Power the Heltec off before changing antennas. Keep the same position, height,
orientation, channel and target. Results show the evidence and its limits.
This is a radio-link comparison, not an SWR, impedance or absolute gain meter.

## Channel bots

Use **Tools > Bots > channel**. Each channel has its own master checkbox,
location, reply interval and **Commands** row. In Commands, check the commands
you want, then check **Enable this channel bot** on its setup page. This choice
is now saved and restored after a restart. Old queued messages are drained
before bots begin replying. Your own radio's messages do not trigger its bot.

**First upgrade from 0.25 or earlier:** enable each desired channel bot once.
Those versions did not save the master choice, so it cannot be recovered.
Command switches, aliases, replies and locations are retained.

Available commands include Test, Help, two custom replies, Weather, Ping, Pong,
Status, Battery, Uptime and Version. All are in the same command list. Tap a
command's name to edit **Triggers**, open **Reply settings**, or use **Preview**.
Preview uses invented examples and transmits nothing. Defaults takes two taps
to reset that command's wording.

Triggers are comma-separated words, up to 48 characters total and 16 per word.
They ignore capital letters and accept an optional leading `!`. Thus
`test,testing` accepts Test, TESTING and !test. Commands match the whole message;
weather also accepts a place after its trigger, such as `wx Ramsbottom`.
A trigger cannot also belong to another command on the same channel.

Replies can contain `{location}`, `{sender}`, `{hops}`, `{snr}`, `{battery}`,
`{uptime}`, `{version}`, `{commands}` and `{default}`. Weather also supports
`{weather}` and requires it or `{default}` so the report is retained. Use
**123 > More** for braces. Templates allow 100 characters; the expanded answer,
including `[bot] `, must fit 120 bytes. Oversized offline replies are not sent;
oversized custom weather wording falls back to the complete weather report.

Edits keep the channel's master choice and cancel any queued answer affected by
that edit. Preview before enabling a command. An interval change applies to all
commands on that channel: Off, 5, 10, 15, 30 or 60 seconds; default 30. Off is
useful for antenna testing. Send fresh requests, waiting for each answer; only
relayed copies of the same original packet are ignored. There is one queued bot
reply at a time across channels. Failed/uncertain replies are not retried.

Saved bots are bound to both your radio and channel key. Settings read/write
errors pause bots and show an error. A received bot response confirms reception
by that bot's radio, not delivery to everyone in the group.

## Wi-Fi and weather

Open **Tools > Setup > Wi-Fi**, enter a 2.4 GHz network and password on the CYD,
then **Save + connect**. Passwords stay masked. **123 > More** offers additional
symbols. Credentials survive app-only firmware updates. Turn Wi-Fi off retains
them; Forget removes them. A missed connection retries in the background.

**Check weather** retrieves the default location's report on screen and sends
no mesh message. To serve weather over mesh, enable **Weather** in that
channel's Commands list and enable the channel bot. Another radio can send
`wx Ramsbottom`, `weather Ramsbottom`, or `wx` for the saved channel location.

Weather supports UK places, Celsius/mph and UTC source times. It is Open-Meteo
model data. Fresh cache lasts 15 minutes; an older usable cached report up to
six hours old is explicitly labelled with its age. Without usable data, an
unavailable reply explains the problem. Other offline commands and messaging
continue without internet. During an uncached secure request, contacts briefly
move to local storage to free memory; browsing/editing resumes afterwards.

## Clock, display and power

**Tools > Setup > Clock** sets the Heltec's UTC clock without internet. An
incorrect radio clock gives incorrect message timestamps. The Heltec may lose
its clock when unpowered; check it after a long power-off.

Setup also controls brightness, dimming and automatic Bluetooth linking.
Reception continues while dimmed; the first tap wakes the display without
pressing a button. Messages hidden while dimmed remain unread.

Use a reliable USB supply and cable. The reported brightness pulsing stopped
on another power source; avoid that original supply/cable combination. Updates
do not erase your Wi-Fi, calibration, Bluetooth pairing, message journal or
other saved settings.


## More tools: alerts, quick texts and saved history

**Tools > More** opens the second tools page. **Main** returns to the original
six tools.

**Alerts > channel** enables a persistent notice for any new incoming message
on that channel. Alerts start off. Enabling begins with future arrivals, and
binds the setting to the current radio and channel key. Old messages already in
the journal do not suddenly become alerts. Messages queued on the Heltec while
the CYD was disconnected can trigger alerts when received.

A pending alert wakes the display and keeps it awake. A slow red border draws
attention without pulsing backlight brightness. The notice shows the channel,
count and latest message. **View** opens the conversation; **Later** dismisses
the popup but leaves it pending. **Seen** acknowledges that channel's pending
notice locally. It sends no radio reply and is separate from normal chat unread
counts. Typing, PIN entry, settings edits and active tests are not interrupted;
the popup waits while a border can still indicate attention. Pending notices
recover from the saved journal after a restart, including messages older than
the latest 80 held in the chat. A changed channel key needs alerts enabled again.
The device must be powered and connected to receive; alerts cannot guarantee
emergency delivery. Keeping the screen awake uses more power.

**Quick texts** has eight editable saved phrases per radio. Open **Write > Quick**
to add one to the current channel or direct-message draft. Existing text and
quotes are retained if the combined message fits 120 characters; otherwise it
asks you to shorten the draft. You must still tap Send. Tools > More > Quick
texts edits the phrases without choosing a recipient or transmitting.

**History** searches the current radio's saved journal, beyond the latest 80
messages in the chat. **Search** accepts a word or sender text; blank finds all.
Matching ignores capital letters and uses plain-letter equivalents for accents.
The filter cycles All, Channels, DMs and This ch (the last selected channel).
The screen shows the latest 24 matches. Refine the query if there are more.
Search runs in small steps, so reception continues. Selecting a result during a
search stops it early; Search > Done starts a full new search.

A saved message opens with larger text and Prev/Next for long bodies. **Reply**
quotes a channel message into a draft. **Chat** on a private result needs one
unique matching saved contact. Other drafts are protected. Messages from before
a saved channel-replacement boundary are excluded so they cannot be mistaken
for the new channel. Saved history remains limited by available local storage;
this update does not export, erase or automatically prune it.

**Help** contains seven short pages covering reading/typing, delivery evidence,
connection checks, coverage tools, alerts, bots, and power/storage. All work
without internet.
