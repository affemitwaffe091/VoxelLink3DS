# VoxelLink3DS launcher (v44)

VoxelLink3DS starts at the dual-screen launcher. The top screen uses an original landscape and wordmark drawn at 400 × 240. The 320 × 240 lower screen supports touch and hardware navigation. Opening the launcher makes no network requests.

| Control | Action |
| --- | --- |
| D-pad, A | Move focus and activate the highlighted button |
| Play | Enter the existing in-memory demo. Local edits last for this session. |
| SELECT | Return from the demo. Resume continues in the same scene. In a connected game SELECT retains its session menu. |
| ZL | Open the account panel. Cancel an active request before going back. |
| Resources on Home | Download or recheck official source assets and nine game effects. |
| R on Home | Open the instance selector. Choose a slot and press A to apply. |
| X on Home | Open the server list. Tap a row to select. Left and right change pages. |
| X / R in Servers | Add a server or edit the selected normal Java profile. Existing entries have a confirmed Remove action. |
| A in Servers | Check status when signed out or start the selected connection when authenticated. Private fixture profiles retain their separate checks. |
| Y on Home | Adjust controls and master volume. Left and right change the value, X resets the draft, Y applies and saves, B discards. |
| L + R + SELECT in demo | Enter or leave diagnostics. Only diagnostics can launch test worlds and benchmarks with ZR and X + Y. |
| START on Home | Exit the app on initial launch. When the demo is paused, START resumes it and L + START exits. |

The editor accepts a server host and optional port. Use the Port key for the separator. Save with Y in the editor. Changing the endpoint clears the vanilla mapping assumption. Enable this option only for a server known to use standard protocol 779 block state IDs.

The launcher keeps the existing settings journal and server profile format. A failed SD write is identified on screen. Sign-in is explicit; v40 introduced opt-in initialization of the private account save archive. The launcher does not install game versions or provide persistent single-player worlds.

## Physical controls during play

The layout follows the physical positions of an Xbox-style gamepad. On the New 3DS the bottom, right, top and left buttons are B, A, X and Y. The existing face-button swap setting exchanges jump and sneak.

| Control | Action |
| --- | --- |
| Circle Pad / C Stick | Move / look |
| L / R | Previous / next hotbar slot. Each press advances one slot, wrapping at both ends. |
| ZL / ZR | Use or place / attack or mine. Hold ZR to mine. For manual completion, tap ZL while mining. |
| B / A | Jump / hold to sneak |
| Double forward | Sprint until you ease off or sneak. Return to neutral between presses within 300 ms. |
| D-pad Up | Cycle camera views |
| START | Open the game menu. START again resumes from the main menu. |
| X / Y in a session | Open the player inventory at the selected hotbar slot / the 2×2 crafting inputs |
| D-pad Down in a session | Drop one selected item |
| D-pad Right in a local test session | Open the chat keyboard. Signed public chat is unavailable. |

In an inventory use the D-pad to move the green cursor, B to pick up or place a stack, L + B for a secondary click and A to close. Tap Y for quick move and X to swap with the selected hotbar slot. These shortcuts act on release so holding X or Y while tapping a slot still works. ZL and ZR page through containers. Special screens may require touch. The server controls which items and crafting results are available.

The demo provides three sample blocks across nine slots. Inventory, crafting and dropping use a connected session. Entity targeting requires a verified avatar hitbox under the crosshair within three blocks and a clear line of sight. Emotes and a player list are unavailable.

## Touch controls during play

- Tap Sprint to toggle sprint while moving forward. Tap Sneak to toggle crouching. Enabling one turns off the other. The physical movement buttons still work.
- Press D-pad Up to cycle first person, rear view and front view. The camera moves closer when solid terrain or an unloaded section gets in the way. It returns to eye level if there is too little space. Third person uses a simple local avatar. Aiming and movement remain relative to the player.
- Opening a menu or inventory hides the buttons and clears both movement toggles. The camera selection survives ordinary menus. Changing worlds or dying restores first person.
- Sprint and Sneak each fill one row in the upper right. The hotbar remains on the bottom edge. The live play display shows known stack counts and item IDs.

## Verification

Run the launcher target in `tools/check-host.sh` to test the input and drawing code. For local preview PNGs compile the same test with `-DLAUNCHER_PREVIEW` and link libpng using `-lpng`. Run it in a scratch directory. The preview uses synthetic server names and the same rotated framebuffer drawing functions used by the console.

Build with `make cia`. The output is for New 3DS in 178 MiB mode only. Physical startup, touch calibration, returning from HOME and resuming a demo require device validation.


## v42 regression recovery and launcher expansion

A v41 user reported that a formerly joinable server now fails with the generic
gameplay payload/state budget error. The message originates from the local
ClientSession packet adapter, not necessarily a server disconnect. v42 reports
numeric packet ID, byte length, and distinct malformed versus local budget
failure, without retaining packets or credentials. v41's unqualified expansion
of decorative item-component codecs is rolled back exactly to v40's
conservative reader for this recovery candidate; v41 controls, staged HUD,
ordinary online use-item changes and sound/actor diagnostics remain. No parser
budget is raised and no malformed packet is silently accepted. The rollback is
not proof of the root cause; real console/server reproduction is outstanding.

Launcher settings now expose the existing journaled master volume, applied to
NDSP immediately on save; reset restores default controls and volume. Existing
server entries can be removed with explicit confirmation; the removal is
committed to the verified SD journal before changing the in-memory list.
An unsuccessful write leaves the list unchanged. No account or world data is
deleted.

## v43 launcher instances

Four fixed slots are available: Default and Instance 1–3. Each has independent
server and settings journals, including master volume. Default keeps the
original file paths. The selected slot is stored in a validated alternating
journal. A failed selection write leaves the current slot active. Switching
is restricted to the idle launcher, clears the previous-server retry state,
and resets the temporary local demo after the on-screen warning. Microsoft
account storage is shared. These are configuration instances, not separate
Minecraft installations or persistent worlds; all use native Java 26.4.1
protocol 779. The host instance journal and launcher tests pass; physical
console validation remains outstanding.


## v44 official resource acquisition

The new Resources page provides explicit acquisition of the supported Java
26.4.1 release, using a signed-in account and the existing confirmed TLS clock
and reviewed CA. Download URLs, sizes and SHA-1 hashes were independently
checked against Mojang's official version manifest, release metadata, asset index
and sounds.json. Requests contain no account credentials. HTTPS only, no
redirects or proxy, certificate and hostname verification, bounded streaming
write to an exclusive staging file, exact size and hash, readback verification,
and rename only after completion. Existing valid files are reused; invalid files
are preserved and reported. Cancel does not remove previously completed files.
A partial current file is discarded on ordinary cancellation or error; interrupted
processes can leave a staging file requiring manual cleanup. No byte-range resume
yet. The idle launcher owns the worker and joins it before curl/SOC shutdown.

Downloads live in sdmc:/voxellink-downloads. The nine small effects are fetched
first, followed by version JSON, asset index and client JAR: 43,371,030 bytes
total. No downloaded Java code is executed. The asset index references another
roughly 485 MB of content; that entire index is not downloaded. Nine selected
official Ogg files are hash-checked and decoded by Tremor into bounded mono
22,050 Hz PCM on the main owner thread at startup or after the worker finishes.
When a supported event is routed, official PCM is preferred over neutral cues;
the existing single-channel NDSP and fallback remain. No music, all-effect
coverage, or physical sound qualification claimed.

The native renderer still requires the separate graphics/model and factual
gameplay tables. The launcher reports whether a graphics catalog file is present,
not whether a complete installation is valid. Full native projection is still
unimplemented. The host helper tools/prepare_official_resources.py accepts the
verified client JAR and exact matched server reports, creates a new private
directory with VFT4, fluid animation, flow sprites, biome kinds, visual registry
and sound ID table. It does not generate all gameplay tables or copy anything
to SD. Never publish the downloaded files or proprietary derived artwork.

Actual host live test: the same downloader built against host libcurl/OpenSSL
retrieved all twelve official files and verified their size and hashes.
All 11,785 asset entries in the downloaded client JAR matched the previous
owner-provided resource tree by name, size and CRC. FFprobe verified all nine
sound files have 44.1/48 kHz mono/stereo and duration below one second. The host
projector produced 37,342 bound states of 37,840, three air states, 495 unsupported
states and 2,619 texture tiles (830 dynamic approximations and 74 invisible
models are included in the bound count). Native ARM and CIA packaging passes do
not establish physical download, graphics installation or sound playback.
