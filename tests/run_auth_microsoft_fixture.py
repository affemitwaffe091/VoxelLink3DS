"""Local-only fixture of the actual separately gated Microsoft-only provider."""
import subprocess
import sys
import tempfile
from pathlib import Path
from urllib.parse import parse_qs
from run_auth_https_fixture import certificate, serve
from run_auth_oauth_fixture import OAuthFixture, CLIENT, DEVICE, GRANT

class IdentityFixture(OAuthFixture):
    polls = 0
    requests = []
    def do_POST(self):
        n = int(self.headers.get("Content-Length", "0"))
        if not (1 <= n <= 2048):
            self.payload(400, {"error":"invalid_request"}); return
        fields = parse_qs(self.rfile.read(n).decode("ascii"), strict_parsing=True)
        if self.path == "/oauth2/v2.0/devicecode" and fields == {"client_id":[CLIENT],"scope":["openid"]}:
            type(self).requests.append("device")
            self.payload(200, {"device_code":DEVICE,"user_code":"TEST-123","verification_uri":"https://microsoft.com/devicelogin","expires_in":100,"interval":5})
            return
        if self.path == "/oauth2/v2.0/token" and fields == {"client_id":[CLIENT],"grant_type":[GRANT],"device_code":[DEVICE]}:
            type(self).requests.append("poll");type(self).polls += 1
            if type(self).polls < 3:
                self.payload(400,{"error":"authorization_pending" if type(self).polls==1 else "slow_down"})
            else:
                self.payload(200,{"token_type":"Bearer","access_token":"synthetic-not-a-credential","id_token":"synthetic-unverified-id-token","expires_in":60})
            return
        self.payload(400,{"error":"invalid_request"})

if __name__=="__main__":
    with tempfile.TemporaryDirectory(prefix="voxellink-ms-identity-fixture-") as work:
        cert,key=certificate(Path(work),"good","localhost")
        wrong,_=certificate(Path(work),"wrong","example.invalid")
        with serve(cert,key,IdentityFixture) as port:
            subprocess.run([sys.argv[1],cert,port,wrong],check=True,timeout=45)
        assert IdentityFixture.requests==["device","poll","poll","poll"],IdentityFixture.requests
        print("Exact identity-only fixture requests verified; no refresh or game service requests.")
