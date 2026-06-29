#!/usr/bin/env python3

import argparse
import logging
import os
import socket
import socketserver
from http.server import BaseHTTPRequestHandler

HERE = os.path.dirname(os.path.abspath(__file__))
EXECUTABLE_PATH = os.path.join(HERE, "chisel")


class ExecutableHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path in ("/"):
            if not os.path.isfile(EXECUTABLE_PATH):
                self.send_response(500)
                self.end_headers()
                self.wfile.write(b"executable not found\n")
                return
            try:
                with open(EXECUTABLE_PATH, "rb") as f:
                    data = f.read()
                self.send_response(200)
                self.send_header("Content-Type", "text/x-sh; charset=utf-8")
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)
            except Exception as e:
                self.send_response(500)
                self.end_headers()
                self.wfile.write(str(e).encode())
        else:
            self.send_response(404)
            self.end_headers()
            self.wfile.write(b"Not found\n")

    def log_message(self, format, *args):
        logging.info("%s - - %s" % (self.client_address[0], format % args))


def run(port: int = 8000):
    handler = ExecutableHandler

    with socketserver.TCPServer(("0.0.0.0", port), handler) as httpd:
        logging.info(f"Serving executable on port {port}")
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            logging.info("Shutting down server")
            httpd.shutdown()

if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO, format="%(message)s")
    parser = argparse.ArgumentParser(description="Serve executable over HTTP")
    parser.add_argument(
        "-p", "--port", type=int, default=8000, help="Port to listen on"
    )
    args = parser.parse_args()
    run(args.port)
