// Stands in for Cloudflare: a D1-like database over dev.py's SQLite, and fetch() to https://maps.test handled by worker.js.
(() => {
  const real = window.fetch.bind(window);
  window.localDB = name => {
    const send = async statements => {
      const res = await real('/sql', { method: 'POST', headers: { 'X-Local-Test': '1' }, body: JSON.stringify({ db: name, statements }) });
      const out = await res.json();
      if (!res.ok) throw Error('D1_ERROR: ' + out.error);
      return out;
    };
    const prepare = (sql, args = []) => ({
      sql, args,
      bind: (...a) => { if (a.includes(undefined)) throw Error('D1_TYPE_ERROR: undefined'); return prepare(sql, a); },
      all: async () => (await send([{ sql, args }]))[0],
      run: async () => (await send([{ sql, args }]))[0],
      first: async () => (await send([{ sql, args }]))[0].results[0] ?? null,
    });
    return { prepare: s => prepare(s), batch: list => send(list.map(({ sql, args }) => ({ sql, args }))) };
  };
  const env = { DB: window.localDB('editor'), ADMIN_KEY: 'practice-owner-key' };
  window.fetch = async (input, init) => {
    const url = String(input.url || input);
    if (!url.startsWith('https://maps.test')) return real(input, init);
    if (window.offline) throw new TypeError('offline');
    const { default: worker } = await import('/worker.js');
    const request = new Request(url, { ...init, cache: 'default' });
    request.headers.set('CF-Connecting-IP', '192.0.2.1');
    return worker.fetch(request, env);
  };
})();
