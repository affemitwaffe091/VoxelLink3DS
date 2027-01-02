# Milestone 9: native online authentication (partial)

## Result

The ordinary application now implements an owner-initiated Microsoft public-client device authorization flow, Xbox user/XSTS token exchange, Minecraft service exchange, profile/ownership verification and profile certificate stages, and a separately verified encrypted Java protocol 779 login path. Only the owner used the real device flow. Neither live tokens, code, account name, UUID, private key nor raw service responses were captured or retained in evidence. No local server, relay or private QA admission was used in Milestone 9. There was no actual public multiplayer join. The ordinary v27 is the latest installed build; the final owner sign-in encountered HTTP403 at Minecraft sign-in before ownership/profile/secure chat certificate acquisition.

## Evidence boundaries

- Administrative Minecraft service app approval is owner-reported from the approval notice, not inferred from a registration. Microsoft public-client flows initially rejected the request (HTTP401). The owner enabled the registered application's public-client flow; Microsoft later returned HTTP200.
- v25 diagnosed an unexpected verified Microsoft device authorization verification URI. A sterile response-shape check in the separately authorized diagnostic established the exact official `/link` path; v26 supports this and the original fixed Microsoft device-login path only. Owner then completed browser authorization and reached the Minecraft exchange through Microsoft and Xbox/XSTS.
- Both v26 and v27 returned Minecraft exchange HTTP403. The safe bounded diagnostic classifier in v27 did **not** recognize its exact registration-error literal. The actual service reason is undisclosed, not proven registration delay or ownership failure. No raw response was logged. No additional attempt or alternate app ID, scope, endpoint, client secret, credential export, or authentication fallback is authorized.
- RTC local time is not UTC. v25 onward uses owner-selected offset and explicit confirmation, with application-only corrected UTC feeding normal TLS and token/certificate expiry checks; no device clock writes or trust exceptions. Owner-selected final offset was not independently verified. Confirm UTC explicitly before any permitted later attempt.

## Implemented and verified separately

| Scope | Evidence |
|---|---|
| Own public application ID, ordinary OAuth device code, bounded parser/expiry/cancel/logout | Neutral HTTPS and native build; real device request HTTP200 and owner browser authorization |
| Xbox user token/XSTS and Minecraft exchange | Neutral full chain; owner reached real Minecraft exchange HTTP403 |
| Minecraft Java ownership/profile + public profile certificate | Neutral verified fixtures only; real service gate not crossed |
| PKI/clock, memory-only tokens, epoch/ticket cancellation, safe privacy UI | Neutral strict fixtures, native linked trust path; sensitive panels excluded from remote capture |
| Java 26.4.1 protocol 779, encrypted login/session join, certificate public packet, secure Join, actual world readiness | Independent neutral encrypted Protocol/ClientSession, no real online join |
| Native menu/profile editor with explicit owner-selected server and mapping assumption | Host and ARM build; no selected external endpoint exercised |
| Standard 178 MiB, 400x240, near four full chunks, precise16, Core2 | Build ABI 28/28, native normal app startup; M8 gameplay receipts separately qualified |
| Signed player chat/LastSeen, broad mods, required resource packs, complete item components | Not fully implemented/qualified; no unsupported fallback represented as success |
| Audio | Disabled, no DSP init; prior M8 physical crash preserved |

## Ordinary rollback/builds

All archived build manifests were verified in full after v27. These hashes identify deployed packages, not authentication acceptance.

| Build | Source | CIA SHA-256 | Manifest SHA-256 |
|---|---|---|---|
| v24 | e300555e4155cbae64f94f8df67fdf6741a5ae55 | 4e73bc9ce7fc320a76143bbc05658723ccb78d546784950d512692794c3316c7 | 5b118b74ce0b3aac1f14ed96b846c550d046e88bd795adfd6e40118fea66b31c |
| v25 | 5c862415ace7825682354e9ca5e766c951db2c34 | 1dd6bffe78b47d4e404232ea412872ad12b4424361383fc585872d3fd2e45583 | 03e4cdaf2ab2aab3ef27682c9361171a777de1446a0821cf60af7498166631d8 |
| v26 | 0bcaa6ff024f94db9aee9a0bb7ade918262d3202 | b998b3c25bca66a0b991c3b4a1621789a54aee8694cd7937c41db411c404e500 | 366d11b6414e2bb95ce9f206e16d2a6441c74923b438c705b4909bf79c739c0a |
| v27 | 1f6b62b09e8f7afc07d95364c9b5e39bc1581349 | 5828a4294a6a2d2fd52b0a23ed9363cd46e6cf6ee0ca2d69b03a6dc5dc14337d | 1d80fbdd4c046a5503260349e7f6e5f39513431c8f32957937c8f48692e3212d |

v27: title 000400000a3e7d00, version 1035/Remaster27, 1,489,344B CIA, executable SHA-256 790dfb04c94c74e0642f1827802885927df93b201d64a2b39e6dfaa9ef77904f. Exact physical startup memory reported 182272KiB. Verified owner-local CA file SHA-256 e356a5219f234da64b8589947e3a6f1ed9fc0906358c8d354d804bf3c0ff2f12, unchanged normal certificate validation. v23 is the prior actual native local gameplay-qualified rollback; v24–27 ordinary auth builds are not real multiplayer-qualified. v24 pre-entry SD error resolved after owner reboot and exact readback; cause unestablished. Later builds verified and launched normally from HOME. No remote title launching.

## Next action

Ask the official Minecraft approval/support channel to confirm service-side activation for the already approved dedicated public app ID and the reason `login_with_xbox` returns HTTP403. Do not retry repeatedly or circumvent the refusal. Only after service clarification and owner authorization should a new owner-initiated sign-in be attempted with the correct UTC offset. Then qualify ownership, profile, certificates and one manually chosen server whose operator permits the client. Never disclose account identifiers or secrets in diagnostics. Preserve MIT source and owner-local proprietary resource sidecars separately. No publication authorized.

## Independently prepared, not installed or merged

- Gameplay f41fb9e: dispenser/dropper/hopper, explicit offhand, recipe discovery, richer unhashable observations and labeled disguised chat; neutral tests and ARM. Signed chat neutral serialization af81a74 is not signer or validator.
- Graphics 8320dff, 2b6881e, 6468e81, 07b4113: authorized local resource projection/verification, optional sky timeline and additional default item previews. Host/ARM only; no new native sidecar deployment.
- These remain separate source branches; no extra late physical build, public network test or publication was performed.
