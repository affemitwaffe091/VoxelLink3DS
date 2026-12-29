"""Local TLS fixtures only. No account data, external requests or stored credentials."""
import contextlib
import http.server
from pathlib import Path
import ssl
import subprocess
import sys
import tempfile
import threading

class Handler(http.server.BaseHTTPRequestHandler):
    def handle(self):
        try:
            super().handle()
        except (BrokenPipeError, ConnectionResetError, ssl.SSLError):
            # Expected when the client refuses a test certificate.
            pass
    def log_message(self, *_):
        pass
    def do_GET(self):
        if self.path == "/redirect":
            self.send_response(302)
            self.send_header("Location", "/success")
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        response = b'{"fixture":true}'
        mime = "application/json; charset=utf-8"
        if self.path == "/non-json":
            mime = "text/plain"
        elif self.path == "/oversized":
            response = b"{" + b"x" * (40 * 1024) + b"}"
        elif self.path != "/success":
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(response)))
        self.end_headers()
        try:
            self.wfile.write(response)
        except (BrokenPipeError, ConnectionResetError, ssl.SSLError):
            pass

def certificate(directory, name, hostname):
    cert = str(directory / (name + ".crt"))
    key = str(directory / (name + ".key"))
    subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048",
                    "-sha256", "-nodes", "-days", "1", "-subj", "/CN=" + hostname,
                    "-addext", "subjectAltName=DNS:" + hostname,
                    "-keyout", key, "-out", cert], check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return cert, key

@contextlib.contextmanager
def serve(cert, key, handler=Handler):
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.minimum_version = ssl.TLSVersion.TLSv1_2
    context.load_cert_chain(cert, key)
    server.socket = context.wrap_socket(server.socket, server_side=True)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        yield str(server.server_address[1])
    finally:
        server.shutdown()
        server.server_close()
        thread.join()

if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="voxellink-tls-fixture-") as work:
        root = Path(work)
        good_cert, good_key = certificate(root, "good", "localhost")
        wrong_cert, wrong_key = certificate(root, "wrong", "example.invalid")
        with serve(good_cert, good_key) as good_port, serve(wrong_cert, wrong_key) as wrong_port:
            subprocess.run([sys.argv[1], good_cert, good_port, wrong_cert, wrong_port],
                           check=True, timeout=40)
