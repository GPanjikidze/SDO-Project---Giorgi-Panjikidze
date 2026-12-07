#!/usr/bin/env python3
"""
Tiny web server for the password cracking time calculator.

It does NOT calculate anything itself: it runs the C program (in its Docker
image) and sends the result back to the browser.

  python3 server.py                          -> http://localhost:8000
  HOST=0.0.0.0 PORT=8000 python3 server.py   -> listen on all interfaces
  CRACK_CMD=./crack python3 server.py        -> use a local binary, no Docker
"""

import os
import shlex
import subprocess
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

HOST = os.environ.get("HOST", "127.0.0.1")
PORT = int(os.environ.get("PORT", "8000"))
CRACK_CMD = shlex.split(os.environ.get("CRACK_CMD", "docker run --rm crack:1.0"))
HERE = os.path.dirname(os.path.abspath(__file__))
MAX_PARAM_LENGTH = 64


def run_crack(charset: str, length: str, rate: str) -> tuple[int, str]:
    """Run the C program. Returns (http_status, text)."""
    args = [charset[:MAX_PARAM_LENGTH], length[:MAX_PARAM_LENGTH], rate[:MAX_PARAM_LENGTH]]
    try:
        # A list (not a shell string) means user input can't inject commands.
        proc = subprocess.run(
            CRACK_CMD + args, capture_output=True, text=True, timeout=15
        )
    except FileNotFoundError:
        return 500, "Error: could not start the calculator (is Docker installed?)\n"
    except subprocess.TimeoutExpired:
        return 500, "Error: the calculator took too long\n"

    if proc.returncode == 0:
        return 200, proc.stdout
    # The C program prints its own error message (e.g. for "abc").
    return 400, (proc.stderr or proc.stdout or "Error: calculation failed").strip() + "\n"


class Handler(BaseHTTPRequestHandler):
    def _send(self, status: int, body: str, content_type: str = "text/plain") -> None:
        data = body.encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", f"{content_type}; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self) -> None:  # noqa: N802 (name required by http.server)
        url = urlparse(self.path)
        if url.path in ("/", "/index.html"):
            with open(os.path.join(HERE, "index.html"), encoding="utf-8") as f:
                self._send(200, f.read(), "text/html")
        elif url.path == "/calculate":
            q = parse_qs(url.query)
            status, text = run_crack(
                q.get("charset", [""])[0],
                q.get("length", [""])[0],
                q.get("rate", [""])[0],
            )
            self._send(status, text)
        else:
            self._send(404, "Not found\n")


if __name__ == "__main__":
    server = ThreadingHTTPServer((HOST, PORT), Handler)
    print(f"Serving on http://{HOST}:{PORT}  (calculator: {' '.join(CRACK_CMD)})")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopped.")
