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
        text = text.replace('</style>', (HERE / 'preview.css').read_text() + '</style>')
        text = text.replace('<title>AlphaESS2MQTT</title>', '<title>AlphaESS2MQTT · Blau / Silber</title><link rel="icon" type="image/svg+xml" href="/favicon.svg"><link rel="apple-touch-icon" sizes="180x180" href="/apple-touch-icon.png"><meta name="theme-color" content="#234F85">')
        text = text.replace('<header><div><h1>', '<header><div class="brand"><img src="/apple-touch-icon.png" alt=""><div><h1>')
        text = text.replace('</div></div><button class="primary" id="poll"', '</div></div></div><button class="primary" id="poll"')
        text = text.replace('Vorschau · simulierte Daten. Änderungen betreffen ausschließlich diese Vorschau.', 'Designvorschlag Blau / Silber · Alle Daten sind simuliert. Keine Geräteverbindung.')
        text = text.replace('<nav class="tabs"', '<div class="palette"><span><i style="background:#234F85"></i>Blau</span><span><i style="background:#EDF0F4"></i>Silber</span><span><i style="background:#FFFFFF"></i>Weiß</span><span><i style="background:#17613B"></i>Messwerte &amp; Erfolg</span></div><nav class="tabs"')
        text = text.replace('<div class="panel"><h2>Geräteabfragen</h2>', '<div class="panel"><h2>Diagnosedaten</h2><dl id="diagnostic-details"></dl></div><div class="panel"><h2>Geräteabfragen</h2>')
        start = text.index('function renderDiagnostics(){')
        end = text.index('function renderFirmware(){', start)
        text = text[:start] + (HERE / 'diagnostics.js').read_text() + '\n' + text[end:]
        # A stale cached result must never keep showing a green check after API failure.
        text = text.replace('state.online=false;if(state.firmware)', 'state.online=false;renderDiagnostics();if(state.firmware)')
        return text.encode()


class Handler(preview.Handler):
    def do_GET(self):
        icons = {'/favicon.svg': ('favicon.svg', 'image/svg+xml'), '/apple-touch-icon.png': ('apple-touch-icon.png', 'image/png')}
        if self.path in icons:
            name, mime = icons[self.path]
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
