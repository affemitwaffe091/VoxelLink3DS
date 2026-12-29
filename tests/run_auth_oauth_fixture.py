"""Synthetic OAuth HTTP contract fixture. Local TLS only; no real service or token."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from urllib.parse import parse_qs

from run_auth_https_fixture import Handler, certificate, serve

CLIENT = "f1c71000-dead-beef-ffff-000000000001"
DEVICE = "fixture-device-noncredential"
ACCESS = "fixture-access-noncredential"
REFRESH = "fixture-refresh-noncredential"
ROTATED = "fixture-refresh-rotated-noncredential"
GRANT = "urn:ietf:params:oauth:grant-type:device_code"

class OAuthFixture(Handler):
    polls = 0
    requests = []
    def payload(self, code, body):
        data = json.dumps(body, separators=(",", ":")).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)
    def do_POST(self):
        try:
            clen = int(self.headers.get("Content-Length", "0"))
            if not (1 <= clen <= 2048):
                raise ValueError("fixture request bounds")
            if self.headers.get("Content-Type") != "application/x-www-form-urlencoded":
                raise ValueError("fixture content-type")
            pairs = parse_qs(self.rfile.read(clen).decode("ascii"),
                             keep_blank_values=False, strict_parsing=True)
            if any(len(values) != 1 for values in pairs.values()):
                raise ValueError("fixture duplicate parameters")
            fields = {k: v[0] for k, v in pairs.items()}
        except (ValueError, UnicodeError):
            self.payload(400, {"error":"invalid_request"})
            return
        if self.path == "/oauth2/v2.0/devicecode" and fields == {
                "client_id": CLIENT, "scope":"fixture.scope offline_access"}:
            type(self).requests.append("device")
            self.payload(200, {
                "device_code": DEVICE,
                "user_code": "TEST-123",
                "verification_uri": "https://microsoft.com/devicelogin",
                "expires_in": 100, "interval": 5
            })
            return
        if self.path == "/oauth2/v2.0/token" and fields == {
                "client_id": CLIENT, "grant_type": GRANT, "device_code": DEVICE}:
            type(self).requests.append("poll")
            type(self).polls += 1
            if type(self).polls <= 2:
                self.payload(400, {"error": "authorization_pending" if type(self).polls == 1
                                   else "slow_down"})
            else:
                self.payload(200, {"token_type":"Bearer", "expires_in":60,
                                   "access_token":ACCESS,"refresh_token":REFRESH})
            return
        if self.path == "/oauth2/v2.0/token" and fields == {
                "client_id":CLIENT, "grant_type":"refresh_token",
                "refresh_token":REFRESH, "scope":"fixture.scope offline_access"}:
            type(self).requests.append("refresh")
            self.payload(200, {"token_type":"Bearer", "expires_in":60,
                               "access_token":ACCESS,"refresh_token":ROTATED})
            return
        self.payload(400, {"error":"invalid_request"})

if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="voxellink-oauth-fixture-") as work:
        cert, key = certificate(Path(work), "good", "localhost")
        wrong_cert, _ = certificate(Path(work), "wrong", "example.invalid")
        with serve(cert, key, OAuthFixture) as port:
            subprocess.run([sys.argv[1], cert, port, wrong_cert], check=True, timeout=45)
        assert OAuthFixture.requests == ["device", "poll", "poll", "poll", "refresh"], OAuthFixture.requests
        print("Exact OAuth fixture request sequence: device, poll x3, refresh (no unauthorized requests)")
