# Brush Head Reset (Flipper Zero)

A [Flipper Zero](https://flipperzero.one/) app to **read and reset the wear counter**
stored on the NTAG213 chip embedded in many smart toothbrush heads — including
heads compatible with **Philips Sonicare BrushSync**.

It lets you keep using a brush head you judge still good (or re-zero a head whose
counter you want to manage yourself), instead of being told to bin it on a fixed
timer. Use it only on brush heads **you own**.

> [!IMPORTANT]
> **Not affiliated.** This is an independent, unofficial project. It is **not
> affiliated with, authorized, sponsored, maintained, or endorsed by Koninklijke
> Philips N.V.** "Philips", "Sonicare" and "BrushSync" are trademarks of their
> respective owners and are used here **only nominatively**, to describe what the
> tool is compatible with. No Philips firmware, artwork, or logo is included or
> distributed.

## Install (pre-built)

Grab the `.fap` for your firmware from the [**latest release**](../../releases/latest) —
`official-release`, `official-dev`, `unleashed` or `momentum` — copy it to
`SD Card / apps / NFC` (via [qFlipper](https://docs.flipper.net/qflipper) or the SD card),
then open **Apps → NFC → Brush Head Reset**. A step-by-step project page is published with
GitHub Pages from [`docs/`](docs/): <https://ilionel.github.io/flipper-brush-head-reset/>.

## What it does

Smart brush heads carry a tiny **NTAG213** NFC tag (NfcA, 13.56 MHz). One page
holds the accumulated **brushing time in seconds**; the handle reads it to decide
when to nag you for a replacement. This app reads that page, shows the usage, and —
with the head's own per-head password — can write it back to a value of your choice
(0 = brand new).

- **Read brush head** — the recognised family name (or the raw model code), a usage
  gauge (% and minutes) and the computed password. Press **Right** for a detail page
  (UID, MFG, raw seconds, PWD); **OK** saves the read to the SD card.
- **Reset to new** — set the counter back to 0%.
- **Save / Restore** — store a read to the SD card and write it back later. Restore only
  writes to the head the record was saved from (the UID is checked before authenticating).
- **Advanced**
  - **Set life** — try to reprogram the rated-life field (page 33). Locked on every head
    tested so far, so in practice this is a lock diagnostic.
  - **Change type** — rewrite the brush-head type byte (page 31, writable and reversible).
  - **Set usage %** / **Set usage min** — write any target you want. The % is relative
    to the rated life of the **last head read** this session (the nominal ~3 months before
    any read), so read the head first if heads with different lives are around.
  - **Password calc** — compute a head's password from its UID + MFG code (offline).
  - **Models** — list the brush-head families the app recognises.
  - **Head fields** — decode the raw on-tag fields (type, rated life, last intensity/mode).
  - **Lock probe** — map which pages are writable vs locked by writing each page's own
    bytes back (the data does not change). As with any EEPROM write, losing the field in
    the middle of a page write can in principle leave that page corrupted, writable pages
    included (31 = type, 36 = counter): hold the head still and save it first.
- **About**.

### Model / brand database

Each head stores an NDEF URL identifying its ecosystem. On a read, the app matches
that URL against a small registry (`soniclear_models.c`) to show the **family name**
(e.g. *Sonicare BrushSync*) and to use that family's **rated life** for an accurate
usage percentage. Unknown heads can still be **read** (they show their raw MFG code), but
every write is refused **before any password is sent** unless the head's NDEF URL is in the
registry: a foreign NTAG213 would otherwise take a lockout strike from a wrong password.

Adding a brand is one table row — a unique substring of its NDEF URL, a friendly
name and the rated brushing life in seconds. Contributions welcome.

Every write (Reset / Set usage / Restore) first shows a **confirmation screen** with the
target value; you confirm *before* placing the head, then make a single still placement
for the whole read → authenticate → write → verify session.

The write password is **computed** from the tag's UID + factory code, so it is never
guessed. The tag only ever processes a single *accepted* authentication; a genuine
rejection is never retried (see [Safety](#safety-against-permanent-lockout)), so the
tag's 3-failed-attempts permanent lockout can't be triggered by normal use.

## How the counter is encoded

Reverse-engineered from real heads (no proprietary code used). The **full page-by-page
layout, field encodings and lock structure are in [MEMORY_MAP.md](MEMORY_MAP.md)**; the
essentials:

| Item | Detail |
|------|--------|
| Tag | NTAG213, 7-byte UID, 45 pages |
| Counter | page `0x24`, bytes 0-1 = brushing **seconds**, little-endian 16-bit |
| Page 0x24 bytes 2-3 | last-session **intensity** + **brush mode** (data, preserved on write — not a fixed frame) |
| Fresh head | counter `00 00` (bytes 2-3 left as-is) |
| "Replace" threshold | rated life at page `0x21` = ~`0x5460` = 21600 s = 180 × 2-min sessions ≈ 3 months |
| Model | page `0x1F` byte 2 = brush-head **type** (`0x01–0x16`) |
| Checksum | none on the counter |
| Protection | pages ≥ 16 are password-write-protected (`AUTH0`), `AUTHLIM = 3`; identity/life block (32-35) and NDEF (4-15) are **locked** |

The per-head password is derived from the UID and the factory MFG string with a pair
of CRC16-CCITT passes (algorithm credit: [@ATC1441](https://github.com/atc1441)). It
depends only on the head, not the handle.

## Build

Built as a standalone `.fap` against the Flipper SDK with [`ufbt`](https://github.com/flipperdevices/flipperzero-ufbt):

```sh
ufbt            # builds dist/brush_reset.fap
ufbt launch     # build + install + run on a connected Flipper
```

Copy `dist/brush_reset.fap` to `/ext/apps/NFC/` on the SD card to install manually.

The 10×10 app icon can be regenerated with `python3 gen_icon.py` (needs Pillow).

## Host tool

`soniclear.py` (Python 3, standard library only) computes the password and decodes the
counter offline, from a Flipper `.nfc` dump, a `.soniclear` record saved by the app, or
raw values:

```sh
python3 soniclear.py dump.nfc
python3 soniclear.py head.soniclear
python3 soniclear.py --uid 04112233445566 --mfg "010203 99Z"
```

## Usage

1. Pop the brush head off the handle.
2. Open **NFC → Brush Head Reset** and pick an action.
3. Lay the **base of the head flat on the back of the Flipper** and **hold it still**
   until the operation finishes. The head's coil is tiny — stable coupling matters,
   especially for a write. Transient coupling drops are retried automatically; if a
   write still ends with "No tag answer", reposition and try again — up to the limit
   described in [Safety](#safety-against-permanent-lockout).

## Safety against permanent lockout

The tag is configured with `AUTHLIM = 3`: after **3 consecutive failed**
`PWD_AUTH` attempts it locks protected memory **permanently**. A *successful*
auth resets that counter. A correct password is never refused, so the risk only exists if
the computed password is wrong for a head (an unknown model, a different algorithm). The
app limits what such a head can cost:

- The password is **computed** from the head (UID + MFG), never guessed, and it is only
  ever sent to a head whose NDEF URL is recognised (see the model registry).
- A **refusal** (the tag answered "no") stops the operation at once and **blocks that
  head for good**: its UID is written to `apps_data/soniclear/auth_refused.txt` and no
  password is ever sent to it again, even after an app restart ("Password rejected" →
  "STOP - head now blocked", then "Blocked: pwd refused"). Delete that file only once you
  know why the password was refused.
- A **timeout** ("No tag answer") usually means the tag never got the command — but it can
  also hide a refusal whose reply was lost. So until a head's password has been
  **confirmed** by one successful auth, at most **2** unanswered attempts are allowed per
  app session ("Blocked: no answer x2" after that; restart the app to try again). That
  caps the hidden cost at 2 of the 3 strikes. Once the password is confirmed, a timeout
  cannot be a strike, so re-authenticating after a drop is free (the Lock probe relies on
  this; before confirmation it makes one attempt per coupling window).
- The 2-attempt counter lives in memory: it is reset when the app restarts, while the
  tag's own counter is not. On a supported head this never matters (its password is
  right); on an unrecognised one no password is sent at all.

## Disclaimer

Provided "as is", for personal use on hardware you own, for interoperability,
repair and educational purposes. You are responsible for complying with your local
laws and any applicable terms. The authors accept no liability for damage to tags,
devices, or anything else.

## License

**GPL-3.0** — see [LICENSE](LICENSE). Copyright (C) 2026 lionel.

## Acknowledgements

Builds on prior open reverse-engineering: [Cyrill Künzi](https://kuenzi.dev/toothbrush/)
(teardown + password sniffing), [Aaron Christophel / @ATC1441](https://github.com/atc1441)
(password algorithm), [mbirth](https://blog.mbirth.uk/2026/03/29/sonicare-brush-head-nfc-data.html)
(NFC field mapping), [nfc.cool](https://nfc.cool/blog/reset-sonicare-brush-head-nfc/),
[nicjes/SonicareGenerator](https://github.com/nicjes/SonicareGenerator), and the
[NXP NTAG213 datasheet](https://www.nxp.com/docs/en/data-sheet/NTAG213_215_216.pdf).
