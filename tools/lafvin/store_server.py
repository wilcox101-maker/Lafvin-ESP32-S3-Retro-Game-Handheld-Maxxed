# Stand-in for GitHub for store_qemu.sh: a folder over TLS on port 8443, with an unknown certificate on 8444
# and without TLS on 8446.
# /dl/<file> is answered as GitHub does for a release file, with a redirect to an address of about 940 characters.
#   store_server.py <folder> <folder with good.pem/.key and bad.pem/.key>
import http.server
import os
import ssl
import sys
import threading

ROOT, KEYS = sys.argv[1:3]


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def answer(self, status, body=b"", length=None, **headers):
        self.send_response(status)
        for name, value in headers.items():
            self.send_header(name, value)
        self.send_header("Content-Length", str(len(body) if length is None else length))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        name = os.path.basename(self.path.split("?")[0])
        if self.path.startswith("/dl/"):
            address = "https://10.0.2.2:8443/%s?sig=" % name
            return self.answer(302, Location=address + "x" * (940 - len(address)))
        if name == "plain.json" and isinstance(self.connection, ssl.SSLSocket):  # to a list that is there, but without TLS
            return self.answer(302, Location="http://10.0.2.2:8446/apps.json")
        path = os.path.join(ROOT, "apps.json" if name == "short.json" else name)
        if not os.path.isfile(path):
            return self.answer(404, b"404: Not Found")
        body = open(path, "rb").read()
        if name == "short.json":  # the connection ends half way
            self.answer(200, body[:len(body) // 2], len(body))
            self.close_connection = True
            return None
        return self.answer(200, body)


def serve(port, name=None):
    server = http.server.ThreadingHTTPServer(("127.0.0.1", port), Handler)
    if not name:
        return server.serve_forever()
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(os.path.join(KEYS, name + ".pem"), os.path.join(KEYS, name + ".key"))
    server.socket = context.wrap_socket(server.socket, server_side=True)
    server.serve_forever()


threading.Thread(target=serve, args=(8444, "bad"), daemon=True).start()
threading.Thread(target=serve, args=(8446,), daemon=True).start()
serve(8443, "good")
