"""Local web server for the RhodeyRoutes interactive demo (stdlib only).

Run from anywhere after building build/rr.exe (or build/rr):

    python scripts/serve_demo.py

Then open http://localhost:8000 in a browser.
"""

import csv
import gzip
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import socket
import subprocess
import sys
import threading
from urllib.parse import parse_qs, urlparse

HOST = "localhost"
PORT = 8000

ROOT = Path(__file__).resolve().parent.parent
DEMO_HTML = ROOT / "demo" / "index.html"

REGION_FOLDERS = {
    "uri": "uri",
    "sk": "southkingstown",
    "wash": "washington",
    "ri": "ri",
}

# Cache serialized (raw_json, gzip_json) bytes per region key so switching
# back to a region avoids re-reading and re-encoding the CSVs.
_data_cache = {}
_cache_lock = threading.Lock()


def find_exe():
    for name in ("rr.exe", "rr"):
        candidate = ROOT / "build" / name
        if candidate.is_file():
            return candidate
    return None


def load_region_payload(region_key):
    with _cache_lock:
        cached = _data_cache.get(region_key)
    if cached is not None:
        return cached

    folder = REGION_FOLDERS[region_key]
    region_dir = ROOT / "data" / folder
    nodes_path = region_dir / "nodes.csv"
    edges_path = region_dir / "edges.csv"

    nodes = []
    with nodes_path.open("r", newline="", encoding="utf-8") as handle:
        reader = csv.reader(handle)
        next(reader, None)  # id,lat,lon
        for row in reader:
            if not row:
                continue
            nodes.append([int(row[0]), float(row[1]), float(row[2])])

    # Mirror src/graph.h: keep duplicate (u, v) edges at their minimum length.
    best_edge = {}
    with edges_path.open("r", newline="", encoding="utf-8") as handle:
        reader = csv.reader(handle)
        next(reader, None)  # u,v,length
        for row in reader:
            if not row:
                continue
            u = int(row[0])
            v = int(row[1])
            length = float(row[2])
            pair = (u, v)
            prev = best_edge.get(pair)
            if prev is None or length < prev:
                best_edge[pair] = length

    edges = [[u, v, length] for (u, v), length in best_edge.items()]
    raw = json.dumps({"nodes": nodes, "edges": edges}, separators=(",", ":")).encode("utf-8")
    compressed = gzip.compress(raw, compresslevel=6)
    payload = (raw, compressed)

    with _cache_lock:
        _data_cache[region_key] = payload
    return payload


def parse_int_param(params, name):
    values = params.get(name)
    if not values or len(values) != 1:
        raise ValueError(f"missing parameter: {name}")
    try:
        return int(values[0])
    except ValueError as err:
        raise ValueError(f"invalid integer for {name}: {values[0]!r}") from err


class DemoHandler(BaseHTTPRequestHandler):
    def send_bytes(self, status, content_type, body, extra_headers=None):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        if extra_headers:
            for k, v in extra_headers.items():
                self.send_header(k, v)
        self.end_headers()
        self.wfile.write(body)

    def send_json_error(self, status, message):
        body = json.dumps({"error": message}).encode("utf-8")
        self.send_bytes(status, "application/json; charset=utf-8", body)

    def do_GET(self):
        parsed = urlparse(self.path)
        path = parsed.path

        if path in ("/", "/index.html"):
            if not DEMO_HTML.is_file():
                self.send_json_error(500, f"missing {DEMO_HTML}")
                return
            self.send_bytes(200, "text/html; charset=utf-8", DEMO_HTML.read_bytes())
            return

        if path == "/data":
            self.handle_data(parse_qs(parsed.query))
            return

        if path == "/route":
            self.handle_route(parse_qs(parsed.query))
            return

        self.send_json_error(404, "not found")

    def handle_data(self, params):
        keys = params.get("region")
        region = keys[0] if keys else ""
        if region not in REGION_FOLDERS:
            self.send_json_error(400, f"unknown region: {region!r}")
            return

        try:
            raw, compressed = load_region_payload(region)
        except OSError as err:
            self.send_json_error(500, f"failed to read region data: {err}")
            return

        accept_enc = self.headers.get("Accept-Encoding", "")
        if "gzip" in accept_enc:
            self.send_bytes(
                200,
                "application/json; charset=utf-8",
                compressed,
                {"Content-Encoding": "gzip", "Vary": "Accept-Encoding"},
            )
        else:
            self.send_bytes(200, "application/json; charset=utf-8", raw)

    def handle_route(self, params):
        keys = params.get("region")
        region = keys[0] if keys else ""
        if region not in REGION_FOLDERS:
            self.send_json_error(400, f"unknown region: {region!r}")
            return

        try:
            start_id = parse_int_param(params, "start")
            goal_id = parse_int_param(params, "goal")
        except ValueError as err:
            self.send_json_error(400, str(err))
            return

        exe = find_exe()
        if exe is None:
            self.send_json_error(
                500,
                "build/rr.exe not found. Build it first: "
                "g++ -std=c++17 -O2 -Wall -Wextra -o build/rr.exe "
                "src/main.cpp src/bfs.cpp src/dijkstra.cpp src/astar.cpp",
            )
            return

        folder = REGION_FOLDERS[region]
        cmd = [str(exe), f"data/{folder}", "--nodes", str(start_id), str(goal_id)]
        proc = subprocess.run(cmd, cwd=ROOT, capture_output=True)
        if proc.returncode != 0:
            err_msg = proc.stderr.decode("utf-8", errors="replace").strip()
            self.send_json_error(500, err_msg or f"rr exited with code {proc.returncode}")
            return

        accept_enc = self.headers.get("Accept-Encoding", "")
        if "gzip" in accept_enc and len(proc.stdout) > 4096:
            body = gzip.compress(proc.stdout, compresslevel=4)
            self.send_bytes(
                200,
                "application/json; charset=utf-8",
                body,
                {"Content-Encoding": "gzip", "Vary": "Accept-Encoding"},
            )
        else:
            self.send_bytes(200, "application/json; charset=utf-8", proc.stdout)

    def address_string(self):
        return self.client_address[0]

    def log_message(self, fmt, *args):
        sys.stderr.write(f"[demo] {self.address_string()} - {fmt % args}\n")


class ReusableThreadingHTTPServer(ThreadingHTTPServer):
    allow_reuse_address = True
    daemon_threads = True


class ReusableThreadingHTTPServerV6(ReusableThreadingHTTPServer):
    address_family = socket.AF_INET6


def main():
    if find_exe() is None:
        print(
            "Warning: build/rr.exe not found. Build it with:\n"
            "  g++ -std=c++17 -O2 -Wall -Wextra -o build/rr.exe "
            "src/main.cpp src/bfs.cpp src/dijkstra.cpp src/astar.cpp",
            file=sys.stderr,
        )
    servers = [ReusableThreadingHTTPServer(("127.0.0.1", PORT), DemoHandler)]
    # On Windows, "localhost" resolves to ::1 before 127.0.0.1; listening on
    # both loopback addresses avoids a 2-second IPv6 fallback delay.
    try:
        v6 = ReusableThreadingHTTPServerV6(("::1", PORT), DemoHandler)
        threading.Thread(target=v6.serve_forever, daemon=True).start()
        servers.append(v6)
    except OSError:
        pass

    print(f"Serving RhodeyRoutes demo at http://{HOST}:{PORT}", flush=True)
    try:
        servers[0].serve_forever()
    except KeyboardInterrupt:
        print("\nShutting down.")
    finally:
        for srv in servers:
            srv.shutdown() if srv is not servers[0] else None
            srv.server_close()


if __name__ == "__main__":
    main()