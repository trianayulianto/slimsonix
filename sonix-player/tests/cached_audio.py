"""Run from sonix-player after make build_tests/test_cached_audio."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
from threading import Thread
import re


class Fixture(BaseHTTPRequestHandler):
    def do_GET(self):
        data = sources[int(self.path[1:])]
        match = re.fullmatch(r'bytes=(\d+)-(\d+)', self.headers.get('Range', ''))
        if match:
            start, end = map(int, match.groups())
            assert 0 <= start <= end < len(data)
            self.send_response(206)
            self.send_header('Content-Range', f'bytes {start}-{end}/{len(data)}')
            data = data[start:end+1]
        else:
            self.send_response(200)
        self.send_header('Content-Type', 'audio/mpeg' if self.path == '/2' else 'application/octet-stream')
        self.send_header('Content-Length', str(len(data)))
        self.end_headers()
        self.wfile.write(data)


with TemporaryDirectory(dir='/dev/shm') as root, ThreadingHTTPServer(('127.0.0.1', 0), Fixture) as server:
    sources = []
    for name, flags in [('a.mp4', '-c:a aac -movflags empty_moov+default_base_moof+global_sidx -frag_duration 1000000'),
                        ('b.webm', '-c:a libopus -cluster_time_limit 1000'),
                        ('radio.mp3', '-c:a libmp3lame'), ('local.wav', '-c:a pcm_s16le')]:
        run(['ffmpeg', '-loglevel', 'error', '-f', 'lavfi', '-i', 'anoisesrc=r=48000:d=80:seed=42',
             '-ac', '2', '-b:a', '160k', *flags.split(), name], cwd=root, check=True)
        if name != 'local.wav':
            sources.append((Path(root) / name).read_bytes())
    Thread(target=server.serve_forever, daemon=True).start()
    run([Path('build_tests/test_cached_audio').resolve(), str(server.server_port),
         str(len(sources[0])), str(len(sources[1]))], cwd=root, check=True, timeout=30)
