# Local account privacy contract

Account authentication is an explicit interactive operation of the console owner.
Only the local bottom-screen panel can display the temporary device-code and the
profile display name. R is a held opt-in to show either, not a toggle. Display
only with a currently matching flow state and an unexpired device-code deadline.
Never display login passwords or access/refresh tokens. Do not copy the temporary
code to files, remote messages, screenshots, telemetry, test traces or build
receipts. The owner independently opens the fixed Microsoft verification URL.

The console owner must compare device UTC against an independent clock before
sign-in; the clock confirmation is local only and does not replace TLS trust.
Session credentials remain volatile and are retired on sign-out, expiry,
cancellation and stop. Account switching is sign-out followed by an explicit new
sign-in. No remembered credentials are written to the settings/profile files.

Remote QA must stop screenshots/framebuffer reads while the account panel may be
active (including wait/expiry and any private reveal). Privileged remote capture
is outside this app's reliable control; the app does not claim screenshot blocking.
Use generic stages only, with the owner's explicit confirmation after the account
panel is cleared. No automated authorization or retrieval of screen codes.

The native owner must clear private bottom-console pixels on release, focus loss,
expiry, cancellation, and exit, independent of the GPU command queue, before
waiting for a fence. AuthPrivateScreen tracks only the kind of private pixels
drawn, not their data. Account-specific content is never included in the generic
server-menu account status. Existing startup receipts contain fixed stage
strings; QA trace records are numeric and fixture-limited. Final integration must
preserve this boundary and avoid raw service responses or account/profile strings
in diagnostics.

The independent neutral lifecycle regression verifies explicit local consent,
held reveal, release/focus/expiry invalidation, immediate snapshot retirement on
logout, fresh account generation, and token-expiry retirement. It does not contact
any account service or verify physical remote-capture exclusion.
