# Authentication

## Installed CIA from v37

The account screen displays the device code until it expires or the panel
closes. Completing sign-in requests offline access and remembers one account.
Only the refresh token and confirmed UTC offset are saved in the installed
title’s private save archive. The console protects this archive at rest.
Privileged homebrew and save exports can still access account data. Keep
backups private. There is no loose file fallback or 3DSX persistence.

Startup rechecks the clock and CA bundle before renewing through Microsoft.
The client checks Xbox, Java ownership, profile and certificate again.
A temporary failure keeps the saved login for retry. An expired or revoked
grant clears it. Use X on Account to remove local access before switching
accounts. Closing the application leaves the saved login intact.

## Historical first native lifecycle checkpoint (2026-12-29)

## What is implemented

`include/auth.hpp` / `source/auth.cpp` provide a small C++17 state machine
for the intended public-client authentication lifecycle. It needs no JVM,
browser engine, credential file or external gameplay proxy. It lets the UI
display only a short code on the initiating device and a locally fixed
Microsoft verification URL. It never accepts a password or lends the code to
another user. The future provider owns the credentials; tokens, device secret,
and arbitrary URLs do not cross the state-machine ABI. No account data is
persisted or logged. Refresh is explicitly opt-in and memory-only, and the
profile must remain the same. A stale/expired/unauthorized session cannot join.

The sequence is local consent and provisioned app identity -> browser consent
-> Microsoft -> Xbox user -> Xbox service authorization -> Minecraft token ->
Java entitlement -> profile -> ready. Each tick performs at most one exchange;
the UI should run it on a worker and honor next_action_s. Poll interval, slow
down, transient backoff, timeout, cancellation, provider rejection, TLS evidence,
nonempty ID/profile, entitlement and user-initiated session join are enforced.
A failed or canceled transaction invokes provider discard before exposing error.
Default provider is UnavailableAuthTransport: it never contacts a service.
An AuthTransport is dedicated to one flow instance and is a trusted boundary,
not user-supplied script or server plugin. Do not retain request string views
after exchange returns. No provider should mark a reply successful unless the
actual authorized service returned the relevant data over verified TLS.

This checkpoint does **not** implement wire exchanges with Microsoft/Xbox or
Minecraft identity services. No user login, account creation, token issuance,
entitlement lookup on real accounts, developer registration, allowlist
application or approval was attempted. Official eligibility and the applicable
native service contracts are required before enabling a real provider. Do not
ship someone else's client ID or secret; a GUID alone never establishes
permission. There is no offline login pretending to establish ownership.

## External gate for the owner

- [Microsoft Entra app registration](https://learn.microsoft.com/en-us/entra/identity-platform/quickstart-register-app)
  documents the developer/tenant prerequisites, personal-account audience and
  app-assigned ID. Register a dedicated VoxelLink3DS identity in a tenant where
  the owner is authorized to register applications. This is a separate owner
  decision/action; no registration was made during this checkpoint.
- [Microsoft public client guidance](https://learn.microsoft.com/en-us/entra/identity-platform/msal-client-applications)
  identifies device-code authorization as a public-client case. Use the
  supported public-client option only for the intended grant; a native binary
  must not embed a confidential client secret.
- [Microsoft device authorization](https://learn.microsoft.com/en-us/entra/identity-platform/v2-oauth2-device-code)
  documents a user-initiated device flow and bounded polling. The owner should
  verify the personal-account audience and any applicable service scopes.
  This generic flow alone does not grant Xbox or Minecraft API eligibility.
- [Mojang Java Game Service API review/application help](https://help.minecraft.net/hc/en-us/articles/16254801392141-New-Java-Edition-Game-Service-API-Review-or-Application-Process)
  is the relevant official article. Its current rendered English body was
  unavailable in the research browser; the official indexed
  [Portuguese localized body](https://help.minecraft.net/hc/pt-br/articles/16254801392141-Revis%C3%A3o-ou-Processo-de-Aplica%C3%A7%C3%A3o-da-API-de-Servi%C3%A7o-de-Jogo-Java-Edition)
  says in substance that new third-party Game Service API integrations require
  manual review and allowlisting, with existing integrations retaining access.
  It refers to an application form, but the current article renderer did not
  provide the direct form link. Use Mojang's official review page or approved
  support channel to establish eligibility; don't borrow another launcher's ID.
- [Archived official Xbox title-site sign-in guidance](https://learn.microsoft.com/en-us/gaming/gdk/docs/services/fundamentals/s2s-auth-calls/service-authentication/live-website-authentication?view=gdk-2604)
  describes Microsoft-to-Xbox user/service tokens for provisioned websites.
  It is not a native Minecraft client authorization contract, and it refers
  to confidential credentials on services. Do not adapt that confidential
  website pattern to a public handheld app. Current Xbox docs/permissions and
  the exact approved Minecraft service contract must be confirmed before a
  direct wire implementation.
- [Minecraft EULA](https://www.minecraft.net/en-us/eula) and
  [Usage Guidelines](https://www.minecraft.net/en-us/usage-guidelines) inform
  the project's independent branding, assets and genuine-account policy.

No fee, registration approval, supported device grant for Minecraft, or
permission to access any particular game service has been inferred from the
generic identity docs. If the owner obtains permission, add only the project's
assigned non-secret client ID and approved provider capabilities; don't
request account passwords or tokens from the owner. Actual sign-in must be
explicitly initiated by the player using the official sign-in page.

## Native HTTPS readiness

`include/auth_https.hpp` / `source/auth_https.cpp` implement an optional
credential-free **public metadata connectivity probe**, not a login provider.
The only production URL is the official consumer identity discovery endpoint
documented in
[Microsoft Entra MSA federation guidance](https://learn.microsoft.com/entra/external-id/customers/how-to-microsoft-accounts-federation-customers).
No credentials, token POSTs, data from another host or parsed auth endpoint
URLs are accepted by this helper. It checks HTTPS reachability and a bounded
JSON-shaped response only, not the contents of the OpenID metadata.

Enable `VOXELLINK_AUTH_CURL` only with a reviewed libcurl+TLS build. The
default source has no curl dependency and returns unavailable. Enabled builds
require a caller-provisioned trusted CA bundle, correct clock, global curl
initialization and appropriate socket service, and they use peer/hostname
verification, a TLS 1.2 minimum, fixed HTTPS protocol, no redirect/proxy,
bounded response, timeout and no response retention. A missing trust bundle
is a failure, never an insecure fallback. Review libcurl and TLS library
license obligations/security updates before distribution. DroidDeck's
installed ARM portlibs exports curl 8.4.0 with mbedTLS, zlib and libctru, and
its optional source compiles; physical TLS compatibility and current CA bundle
are not yet qualified. Host fixture compiled against installed curl 8.18.0.
Sources: [curl peer validation](https://curl.se/libcurl/c/CURLOPT_SSL_VERIFYPEER.html),
[hostname validation](https://curl.se/libcurl/c/CURLOPT_SSL_VERIFYHOST.html),
[protocol restriction](https://curl.se/libcurl/c/CURLOPT_PROTOCOLS_STR.html).

A real approved transport must still implement bounded parsing, verified
service identities, appropriate consent/entitlements, generation-scoped
credential custody and cleanup. Device auth should not automatically start
after launching the client or persist secrets on FAT SD. Durable storage
would require a separately qualified protected-storage design. No token vault,
credential scraping or alternate unofficial authorization path is included.

## Reproduce

From repository root, `sh tests/run_auth_tests.sh` (host compiler, pkg-config
libcurl, openssl and Python). With installed SDK, set DEVKITPRO and DEVKITARM
to also compile both actual ARM source objects. Test artifacts are under
ignored build/auth. Neutral state tests use explicit synthetic transport; no
accounts, real codes, tokens or endpoints contacted. Local TLS fixture creates
ephemeral certificates and binds only loopback, checks success, untrusted
peer, trusted wrong hostname, redirect refusal, non-JSON and oversized body.
The local fixture variant is rejected at compile time on 3DS.

Verified on DroidDeck: strict C++17/UBSan lifecycle suite, default unavailable
transport, six live loopback HTTPS checks, devkitARM ARM EABI5 auth and optional
TLS source objects. These are host observations and compile evidence only;
no console, real account or public identity endpoint request in these tests.
The SDK and curl library are dependencies, not copied source; project code
authored independently and no final project license chosen in this lane.

## Synthetic wire and protocol-digest follow-up

A separate **host-only** OAuth fixture now binds the lifecycle to actual local
HTTPS POST form serialization and strict bounded fixture JSON parsing. The
only permitted endpoint is a loopback test server, the only app registration
is a synthetic ID, and the parser accepts only synthetic noncredential
values. The test checks device authorization request shape, authorization
pending, slow-down, successful response, and refresh. The mock Xbox and
Minecraft stages remain typed fixture results, not any live wire contract.
Exact server request sequence verified: device start, three polls, one refresh;
unapproved registration did not send any request, and the untrusted TLS
certificate prevented an HTTP request. This is deliberately not transplantable
as a production login transport: no external URLs or actual credentials are
accepted and compile fails if used in a console build. A real provider still
requires the official registration/eligibility and secure service contract.

The profile session-join gate distinguishes legacy signed-hex and explicitly
selected protocol 779 uppercase base32hex digest formats. The latter is a
provisional interoperability format verified against protocol team's public
reference [Botcraft commit eb8e3da](https://github.com/adepierre/Botcraft/blob/eb8e3da251681eb0486393fd7bdb20c0b713574c/botcraft/src/Network/AESEncrypter.cpp)
(lines 232-253, GPLv3 reference only, no code copied). Actual Mojang session
service acceptance not verified. The interface validates shape (40 uppercase
base32hex characters) and passes the format enum to the provisioned provider;
it does not implement any public session-service wire call. Fixture tests
check short/wrong-alphabet rejection and successful modeled admission.

## Milestone 2: touchscreen and identity-only separation

Owner reports dedicated Microsoft Entra registration and Mojang application submitted; game service approval still pending. No credential collection, real authorization request or account traffic in this worktree. Authentication now distinguishes `AuthGoal::microsoft_identity_only` from gameplay. Identity-only stops immediately at the successful identity provider completion, discards the provider context, returns `identity_verified` and exposes no Minecraft profile, join access or refresh storage. This is a separate qualification goal, and the synthetic test confirms exactly two exchanges and one discard. Actual provider remains disabled pending verified configuration and explicit local consent; the submitted review is not treated as game-service authorization.

`AuthPanel` plus `auth_panel_3ds_input/draw` are integrated-facing local UI pieces. Construct the unavailable/default provider and flow, then `AuthPanel panel(flow)`; configure with the owner's verified non-secret registration and actual review state. Identity-only may be selected separately; default gameplay remains blocked while review is pending. On a focused, selected bottom console, feed key-down events into the input adapter and pass the action only for local input. Tick auth on the UI-owned worker; do not call concurrent operations on one flow, and redraw `panel.view()` on the local bottom screen. Tap rows 19/21/23/25 or A/B/X/Y for sign-in, cancel, sign-out, public TLS probe. The public TLS action only raises a one-shot flag (`take_tls_probe_request`), so the integrator controls the worker and trusted CA bundle. No token, password or credential storage API is exposed. Device code is only displayed on the initiating local console, never exported/logged. Cancel and sign-out discard the provider state. No physical UI validation yet.

The standalone `tests/auth_tls_3ds_main.cpp` links as an ARM executable. It uses socket service, curl 8.4.0, mbedTLS and an explicitly provisioned independently reviewed `romfs:/ca.pem` trust file. No network occurs until local A press, and without the bundle or on implausible wall clock the check fails closed. It reaches only public identity metadata over certificate and hostname verified TLS, no tokens/account POST. The clock range is merely a preflight; actual TLS checks remain necessary. Lead exclusively coordinates any physical CIA packaging/review; no console action here. To reproduce the ELF using installed SDK:

`/opt/devkitpro/devkitARM/bin/arm-none-eabi-g++ -specs=3dsx.specs -std=gnu++17 -Wall -Wextra -Werror -fno-rtti -fno-exceptions -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -D__3DS__ -DVOXELLINK_AUTH_CURL -DCURL_STATICLIB -Iinclude -I/opt/devkitpro/libctru/include -I/opt/devkitpro/portlibs/3ds/include source/auth.cpp source/auth_https.cpp source/auth_panel.cpp tests/auth_tls_3ds_main.cpp -L/opt/devkitpro/portlibs/3ds/lib -L/opt/devkitpro/libctru/lib -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lz -lctru -o build/auth/auth_tls_probe.elf`.

Verified: all existing host/loopback tests pass, identity-only flow and new host panel tests pass, native ARM panel source compiles, credential-free TLS probe links. No production credential exchange, physical TLS request or official account verification has occurred.

## Microsoft-only provider implementation

Owner provided the dedicated public Application (client) ID; retained only in
ignored private build/auth/ms-owned-config.h, not source history or docs. The
optional `MicrosoftIdentityTransport` is a real HTTPS implementation of the
official Microsoft personal-account device authorization grant, restricted to
identity-only and the minimal OpenID scope. It will not issue any Xbox,
Minecraft, Graph, refresh or session requests. Production compilation requires
`VOXELLINK_MS_IDENTITY` plus the reviewed build-bound `VOXELLINK_MS_CLIENT_ID`;
otherwise it refuses all registrations. The lead must not enable its explicit
registration_verified constructor flag until the owner confirms the Entra app
supports personal Microsoft accounts and its Authentication > Advanced settings
allow public client flow (see Microsoft public-client documentation above).
A user-entered client ID alone is not sufficient. No app ID selection from
server input, secrets, passwords or token imports. This is separate from Mojang
review; gameplay auth stays unavailable even if Microsoft identity succeeds.

Actual wire provider uses fixed consumer identity endpoints, exact app identity,
minimal scope, explicit local panel start, strict bounded flat response parser,
verified CA/hostname/TLS, no redirects/proxies, response and time bounds.
Opaque short-lived device secret is internal to one generation; cancellation,
expiry or success discards and wipes it. Request/response buffers are bounded,
wiped on destruction; library-internal temporary buffers are not claimed to be
securely erased. The token response is never decoded, copied, exported, cached,
logged, written to disk or used: the implementation only acknowledges successful
issuer response and immediately discards. It does NOT validate signed identity
claims or establish which account logged in. UI reports a Microsoft-only check,
not a Minecraft account. No real account request has been performed.

A separate host-only loopback fixture exercises actual provider source under
`VOXELLINK_MS_LOCAL_FIXTURE`, compiled out on 3DS: local CA/hostname verification,
unprovisioned and wrong-CA refusal, exact request sequence device + 3 polls
(pending, slow-down, completion), no refresh/game service and no profile/join.
All responses synthetic, never real token or code. Production ARM source also
compiles with the separately ignored owner config, while the verified-settings
flag remains unset by default. Local tests do not establish eligibility of the
actual app or physical TLS availability. Integrator must use existing local
AuthPanel with AuthGoal::microsoft_identity_only and the reviewed registration,
trusted CA, explicit user input and approved lifecycle worker. No live identity
request until the owner explicitly initiates it on the device.

## Milestone 3 nonblocking local authentication UI

New `AuthWorker` is a bounded single-command mailbox between the UI/main and
one authentication worker. Configure before starting the worker; use only the
configured worker's `service(monotonic_seconds)` on its thread, with trusted
transport exclusively owned there. The UI snapshots by value (never reads
borrowed mutable worker pointers), renders `snapshot.view()` only to the local
bottom screen and submits local touchscreen/button actions. Device code is
never sent to remote logging; dispose UI snapshot each frame. Sign-in requires
eligible configured view, local input and idle mailbox. Cancel/sign-out
preempt a pending action and immediately invalidate published state; a bounded
in-flight TLS exchange is allowed to retire, then the worker discards provider
state without publishing stale prompt/profile results. Stop sets cancellation;
worker must continue service until `stopped()` and be joined before destroy.
No device calls start automatically, and no token leaves the provider or is
persisted. TLS check remains an explicit one-shot request via `take_tls_request`
for the lead's independently reviewed public-metadata worker; no auth traffic.
No swkbd or applet is needed for device-code UI.

Host threaded UBSan fixture blocks a synthetic provider in exchange, submits
cancel concurrently, verifies stale prompt cannot appear, confirms exactly one
request/one discard and no subsequent polling, cancel-before-service and stop
behavior. Actual libctru LightLock ARM mailbox source compiles. Reproduce:
`c++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -pthread -Iinclude source/auth.cpp source/auth_https.cpp source/auth_panel.cpp source/auth_worker.cpp tests/auth_worker_test.cpp -o build/auth/auth_worker_test`.
The worker cannot claim physical UI/TLS/account qualification. Previous dedicated
registration and actual Microsoft-only provider code remain untouched; public-client
settings must be explicitly confirmed, local consent required, and Mojang game
service access still gated. Identity-only intentionally has no refresh/storage;
only the neutral gameplay lifecycle fixture tests refresh, no production game
service implementation.

## Reviewed trust bundle and physical TLS probe preparation

The ordinary curl-maintained Mozilla trust bundle from [official CA extract](https://curl.se/docs/caextract.html), pinned dated revision [2026-12-03 PEM](https://curl.se/ca/cacert-2026-12-03.pem) and [official digest](https://curl.se/ca/cacert-2026-12-03.pem.sha256), was retrieved over verified HTTPS without redirects or insecure options. Exact 189,475 bytes, 113 certificates, SHA-256 `e356a5219f234da64b8589947e3a6f1ed9fc0906358c8d354d804bf3c0ff2f12`, matched the independently retrieved published digest. This establishes ordinary HTTPS distributor provenance and integrity, not an independently signed bundle. curl documents inherited Mozilla MPL-2.0 data licensing and that conversion excludes Firefox-specific name constraints. Review license/updates and those limitations before public distribution; no project license selected and bundle not committed. No arbitrary extra root or server-derived certificate added. Private test ROMFS staging: build/auth/trust-romfs/ca.pem. Keep immutable when packaged. Future bundle updates need explicit source/hash review.

New `verify_reviewed_ca_bundle` verifies exact length and SHA-256 using standard crypto, enabled by VOXELLINK_AUTH_TRUST_MBEDTLS on console; host test used OpenSSL. Default disabled returns false. Host test passed exact file, altered same-size file, truncated file and absent path. Production Microsoft identity provider now requires this exact reviewed CA before accepting registration and again before each request; test-only localhost provider excluded from production. Certificate and hostname checks remain enabled independently. Pinned bundle identity alone does not establish certificate validity or clock accuracy.

Standalone credential-free probe now verifies its immutable ROMFS CA bundle and compares POSIX time with libctru's documented [milliseconds-since-1900](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/os.h) epoch conversion (difference ≤2 s, broad plausible range). It prints interpreted UTC on local screen and requires the player explicitly compare it against real UTC and press A to authorize the public metadata check. The two clocks may share source and cannot detect a local-time offset themselves. No clock changes, server-time trust or certificate validity bypass; wrong UTC means do not start. No identity/token endpoint contacted. ARM ELF build/auth/auth_tls_reviewed_probe.elf SHA-256 `1571e1dfcf3031e07b6b86b88e49049892a12380faa6b72ab053a68ce193f2aa` links actual curl+mbedTLS with the source auth_trust.cpp and macro VOXELLINK_AUTH_TRUST_MBEDTLS added to previous standalone build. Lead exclusively owns packaging and physical local consent; no device operations performed. Exact native owner-config source object rebuilt with trust gate and local synthetic Microsoft fixture regression passed. Actual physical TLS and public-client settings remain unverified; Mojang approval still required for game-service access.

## Milestone 4 asynchronous credential-free readiness

The native stand-alone probe now uses the same dedicated worker/cancellation
pattern as the application auth panel. `AuthReadiness` is an additive reusable
controller; no secrets, application identifiers, or account traffic. Y takes
a fresh UTC/monotonic snapshot; the user compares displayed UTC with an
independent reference and explicitly presses A within 30 seconds. A cannot
start a check without Y, and a synthetic clock jump, stale confirmation, bad
epoch agreement or monotonic regression fails before transport. The worker
rechecks freshness immediately before verifying the pinned ROMFS CA and issuing
the bounded public metadata GET. B cancels and drops any eventual stale result;
the bounded in-flight HTTPS exchange may retire. START cancels and joins the
worker before curl, SOC or ROMFS teardown. Y/A are not a request to start a
personal sign-in, and no credentials are used. Remote A input is not user consent.
Use `svcGetSystemTick()/(SYSCLOCK_ARM11/1000)` as the monotonic millisecond clock;
`osGetTime()` is wall-clock and must not be used for auth timeouts.

Host UBSan `tests/auth_readiness_test.cpp` verifies two local actions, missing
consent, UTC drift, expired confirmation, cancel before service, stale queued
request, and fail-closed missing reviewed ROMFS. Actual ARM ELF
`build/auth/auth_tls_async_probe.elf` SHA-256
`bfd3e43248e4d64f30cd1aabf0bdffa474fc14ed9f3d36c0242cf3a0210de805`
links libctru, curl and mbedTLS with reviewed trust configuration; immutable
private ROMFS remains `build/auth/trust-romfs/ca.pem` with the pinned digest above.
Lead owns any packaging/physical testing. Hardware currently reserved for
renderer work; physical TLS certificate/UTC acceptance is not yet demonstrated.
No actual account requests, device codes, tokens, or Minecraft service access
occurred. Owner still must confirm Entra public-client configuration and secure
the distinct Mojang API approval. No private client ID or trust material committed.
The readiness GET verifies only generic public Microsoft identity connectivity,
not eligibility or approval of this specific app.

## Milestone 4 lifecycle audit and owner-only status check

The production Microsoft-only provider still deliberately stops after the
successful identity issuer response. It retains only the short-lived device
secret within one worker generation while polling; discard, cancel, expiry,
destruction and terminal success clear it. No usable bearer or refresh token
is retained, persisted or exported. A future approved game provider must
implement its own secret custody and disposal behind AuthTransport; these
fixtures are not evidence of production refresh or game-service authentication.

Fixed two state-machine expiry gaps with neutral fixtures: an expired direct
join now immediately loses ready/profile visibility (discard when refresh is
not opted in; schedule but do not perform refresh in the join call otherwise);
an expired token cannot continue to entitlement/profile operations. Unexpected
join denial now clears the generation instead of preserving apparently ready
status. Tests also cover cancellation while refresh is queued, a denied
refresh, no repeat exchange, and exactly-once discard after logout. Existing
same-account refresh, clock-regression, TLS rejection, synthetic HTTPS OAuth
wire, and threaded cancellation tests remain passing. ARM auth object compiles.

### Manual status check for the owner

- In the official [Microsoft Entra admin center](https://entra.microsoft.com/),
  select your existing VoxelLink3DS registration via Entra ID / App registrations
  in the correct directory. On Overview, privately compare its Application
  (client) ID with the registered configuration. Use the existing registration,
  not one belonging to a launcher or another developer.
- Confirm the supported account audience includes personal Microsoft accounts
  (the intended Xbox/Minecraft audience); see
  [Microsoft app registration documentation](https://learn.microsoft.com/en-us/entra/identity-platform/quickstart-register-app).
  Under Authentication, Advanced settings, verify mobile/desktop public-client
  flows enabled for this public device-code application. Microsoft documents
  this distinction for device authorization in
  [its public-client guidance](https://learn.microsoft.com/en-us/entra/identity-platform/msal-client-applications)
  and [the client-type troubleshooting page](https://learn.microsoft.com/en-us/troubleshoot/entra/entra-id/app-integration/confidential-client-application-authentication-error-aadsts7000218).
  No client secret, passwords, device codes, screenshots with secrets, or token
  exports are needed to report those settings. Changing them is the owner's
  decision; this checklist is read-only.
- Separate game-service eligibility: review the original request's confirmation
  and any response received from Mojang. Follow the submission/status channel
  supplied by that official correspondence. If needed, use
  [Minecraft Help's official Java Edition API review article](https://help.minecraft.net/hc/en-us/articles/16254801392141-New-Java-Edition-Game-Service-API-Review-or-Application-Process)
  and its supported contact route. Its localized official search index
  describes manual review, but the article renderer currently returns only
  site navigation; we could not corroborate a self-service status dashboard,
  documented public approval-status API, or current review ETA. No inference
  that an undocumented status service is impossible. Do not query protected
  game services to infer approval. The existing submission is not proof of
  acceptance; Entra registration, public-client settings, generic identity
  connectivity, and Mojang permission are four distinct milestones.
- Only a documented approval response applicable to this own registration
  would permit future game-service implementation/qualification. The existing
  game-service gate remains closed; no real user login initiated by this task.
