# Stand-in for GitHub: /list/<status>, /dl/<n> -> 302 to a link of exactly n characters, /see/<n> the same as a 303, /asset -> 2 MB,
# /big -> 12 MB, /drop -> promises 12 MB and hangs up after 1 MB
import http.server, ssl, sys, threading, hashlib, json
DATA = bytes(hashlib.sha256(str(i).encode()).digest()[0] for i in range(4096)) * 512
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def do_GET(s):
        p = s.path.split("?")[0].split("/")
        if p[1] in ("dl", "see"):
            n = int(p[2]); u = "https://10.0.2.2:%d/asset?sig=" % s.server.server_address[1]
            s.send_response(302 if p[1] == "dl" else 303); s.send_header("Location", u + "x" * (n - len(u))); s.send_header("Content-Length", "0"); s.end_headers(); return
        if p[1] in ("big", "drop"):
            s.send_response(200); s.send_header("Content-Length", str(len(DATA) * 6)); s.end_headers()
            for _ in range(6 if p[1] == "big" else 1): s.wfile.write(DATA if p[1] == "big" else DATA[:1 << 20])
            s.close_connection = True; return
        b = DATA if p[1] == "asset" else json.dumps({"message": "x" * 40}).encode()
        s.send_response(200 if p[1] == "asset" else int(p[2])); s.send_header("Content-Length", str(len(b))); s.end_headers(); s.wfile.write(b)
    def log_message(s, *a): print(s.server.server_address[1], s.path[:40], len(s.path), a[1:2], flush=True)
def serve(port, name):
    h = http.server.ThreadingHTTPServer(("127.0.0.1", port), H)
    c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain(name + ".pem", name + ".key")
    h.socket = c.wrap_socket(h.socket, server_side=True); h.serve_forever()
threading.Thread(target=serve, args=(8444, "bad"), daemon=True).start(); serve(8443, "good")
