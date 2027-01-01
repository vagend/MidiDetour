#!/usr/bin/env python3
"""Try the shared maps service on this computer. Nothing goes online and nothing is saved.

Run: python3 server/test/dev.py [port]
  /           the editor, connected to a practice list
  /test.html  the automatic checks of the service
  /lists.html the automatic checks of reading note lists and PDFs

The browser runs the real worker.js; this script gives it an in-memory SQLite database in place of D1.
"""
import json, pathlib, re, sqlite3, sys, threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8787
FILES = {
    '/maps.js': (ROOT / 'app/maps.js', 'text/javascript'),
    '/worker.js': (HERE.parent / 'worker.js', 'text/javascript'),
    '/local.js': (HERE / 'local.js', 'text/javascript'),
    '/test.html': (HERE / 'test.html', 'text/html'),
    '/lists.html': (HERE / 'lists.html', 'text/html'),
}
lock, dbs = threading.Lock(), {}


def run_sql(name, statements):
    with lock:
        db = dbs.get(name)
        if db is None:
            db = dbs[name] = sqlite3.connect(':memory:', check_same_thread=False)
            db.row_factory = sqlite3.Row
        with db:
            out = []
            for s in statements:
                cur = db.execute(s['sql'], s['args'])
                out.append({'results': [dict(r) for r in cur.fetchall()]})
            return out


class Handler(BaseHTTPRequestHandler):
    def reply(self, body, kind='application/json', status=200):
        body = body if isinstance(body, bytes) else body.encode()
        self.send_response(status)
        self.send_header('Content-Type', kind + '; charset=utf-8')
        self.send_header('Content-Length', str(len(body)))
        self.send_header('Cache-Control', 'no-store')
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        path = self.path.split('?')[0]
        if path == '/':
            page = (ROOT / 'app/drum-name-assistant.html').read_text()
            head, found, tail = page.partition('const MAPS_API=')
            if not found:
                return self.reply('MAPS_API not found in the editor', 'text/plain', 500)
            tail = tail.split(';', 1)[1]
            page = head + "const MAPS_API='https://maps.test';" + tail
            return self.reply(page.replace('<script>', '<script src="/local.js"></script><script>', 1), 'text/html')
        m = re.fullmatch(r'/(pdfjs|tesseract)/([\w.-]+)', path)
        if m and (ROOT / 'app' / m[1] / m[2]).is_file():
            return self.reply((ROOT / 'app' / m[1] / m[2]).read_bytes(), 'application/gzip' if path.endswith('.gz') else 'text/javascript')
        if path in FILES:
            f, kind = FILES[path]
            return self.reply(f.read_bytes(), kind)
        self.reply('Not found', 'text/plain', 404)

    def do_POST(self):
        # The custom header keeps other web pages from reaching this.
        if self.path != '/sql' or self.headers.get('X-Local-Test') != '1':
            return self.reply('Not found', 'text/plain', 404)
        q = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        try:
            self.reply(json.dumps(run_sql(q['db'], q['statements'])))
        except sqlite3.Error as e:
            self.reply(json.dumps({'error': str(e)}), status=400)

    def log_message(self, *a):
        pass


print(f'Editor: http://localhost:{PORT}/   Checks: http://localhost:{PORT}/test.html', flush=True)
ThreadingHTTPServer(('127.0.0.1', PORT), Handler).serve_forever()
