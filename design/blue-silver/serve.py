"""Local design proposal only. No device, broker or release access."""
import importlib.util
from pathlib import Path
from http.server import ThreadingHTTPServer
import argparse

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location('gateway_preview', HERE.parents[1] / 'tools/preview_website.py')
preview = importlib.util.module_from_spec(spec)
spec.loader.exec_module(preview)


class ProposalPage:
    def read_bytes(self):
        text = (HERE.parents[1] / 'components/alphaess_gateway/gateway.html').read_text()
        return text.encode()


class Handler(preview.Handler):
    def do_GET(self):
        icons = {'/favicon.svg': ('favicon.svg', 'image/svg+xml'), '/apple-touch-icon.png': ('apple-touch-icon.png', 'image/png')}
        path = self.path.removeprefix('/gateway')
        if path in icons:
            name, mime = icons[path]
            data = (HERE / name).read_bytes()
            self.send_response(200)
            self.send_header('Content-Type', mime)
            self.send_header('Content-Length', str(len(data)))
            self.end_headers()
            self.wfile.write(data)
            return
        super().do_GET()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', type=int, default=8767)
    args = parser.parse_args()
    preview.PAGE = ProposalPage()
    server = ThreadingHTTPServer(('127.0.0.1', args.port), Handler)
    server.preview = preview.Preview()
    server.preview.config['alphaess']['via_proxy'] = False
    server.preview.config['proxy'].update(enabled=True, client_ip='192.0.2.20')
    print(f'Design preview: http://127.0.0.1:{args.port}/', flush=True)
    server.serve_forever()
