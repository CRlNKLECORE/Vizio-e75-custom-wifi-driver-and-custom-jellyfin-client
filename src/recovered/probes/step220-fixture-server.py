from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import re
import sys

fixture = Path(sys.argv[1]).resolve()
size = fixture.stat().st_size

class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def do_HEAD(self):
        self.serve(False)

    def do_GET(self):
        self.serve(True)

    def serve(self, body):
        if self.path != "/fixture.mp4":
            self.send_error(404)
            return

        start, end = 0, size - 1
        status = 200
        range_header = self.headers.get("Range")

        if range_header:
            m = re.fullmatch(
                r"bytes=(\d*)-(\d*)",
                range_header
            )

            if not m or not any(m.groups()):
                self.reject_range()
                return

            a, b = m.groups()

            if not a:
                suffix = int(b)

                if suffix <= 0:
                    self.reject_range()
                    return

                start = max(0, size - suffix)
            else:
                start = int(a)
                end = min(int(b), size - 1) if b else size - 1

            if start >= size or start > end:
                self.reject_range()
                return

            status = 206

        length = end - start + 1

        self.send_response(status)
        self.send_header("Content-Type", "video/mp4")
        self.send_header("Content-Length", str(length))
        self.send_header("Accept-Ranges", "bytes")
        self.send_header("Connection", "close")

        if status == 206:
            self.send_header(
                "Content-Range",
                f"bytes {start}-{end}/{size}"
            )

        self.end_headers()
        self.close_connection = True

        sent = 0

        if body:
            try:
                with fixture.open("rb") as f:
                    f.seek(start)

                    while sent < length:
                        chunk = f.read(
                            min(65536, length - sent)
                        )

                        if not chunk:
                            break

                        self.wfile.write(chunk)
                        sent += len(chunk)

            except (BrokenPipeError, ConnectionResetError):
                pass

        print(
            f"HTTP_METHOD={self.command} "
            f"STATUS={status} START={start} END={end} "
            f"BYTES_SENT={sent}",
            flush=True
        )

    def reject_range(self):
        self.send_response(416)
        self.send_header("Content-Range", f"bytes */{size}")
        self.send_header("Content-Length", "0")
        self.send_header("Connection", "close")
        self.end_headers()
        self.close_connection = True

    def log_message(self, *args):
        pass

print(f"FIXTURE_SIZE={size}", flush=True)

ThreadingHTTPServer(
    ("127.0.0.1", 18081),
    Handler
).serve_forever()
