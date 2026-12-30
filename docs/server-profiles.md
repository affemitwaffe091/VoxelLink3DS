# Versioned local server profiles (M6)
Configuration only. This module neither connects to endpoints nor changes auth/session policy.

Example neutral profile file:
```
VLP1
local_java java fixture 127.0.0.1
local_bedrock bedrock fixture 192.168.1.10
example_java java normal example.invalid:25577
example_bedrock bedrock normal example.invalid
END
```
Each entry has a unique lowercase alphanumeric/dash/underscore ID (1–32 bytes), edition, purpose, and endpoint. Fields are separated by exactly one space; lines end in LF, no comments/trailing data. Maximum32 records, 320 bytes per line, 16KiB input. Use existing DNS/IPv4 endpoint validation. Default ports Java25565 and Bedrock19132. Fixture endpoints additionally require private/loopback canonical numeric IPv4 per existing policy, not DNS lookup. Normal profiles may describe explicit servers but cannot grant authentication or ownership; caller must select locally and enforce real edition/authorization policy. No account IDs, device codes, access tokens, passwords, mode-bypass directive or automatic server actions. Loader swaps only after complete validation, writer normalizes explicit ports; caller owns local file and atomic persistence if desired. UI integration pending lead.

Host UBSan generated roundtrip and refusal tests (duplicate, invalid endpoint/ports, public fixture, credential fields, wrong purpose, bounds/trailing), ARMv6K object 5345 bytes, normal host-test registration. No external endpoint calls or Bedrock connectivity implied.
