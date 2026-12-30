// Shared maps service for the Drum Name Assistant. Runs on Cloudflare Workers with a D1 database (binding: DB).
//   GET    /maps?q=words&before=id   newest maps first, one page at a time
//   POST   /maps {map, by, about}    adds a map; map is packed "DM1." text (docs/drum-names-spec.md, section 8)
//   DELETE /maps/:id                 "Authorization: Bearer <key>": the sharer's key from POST, or the owner's ADMIN_KEY
// Anyone can post, so nothing in a request is trusted: maps are unpacked, checked and packed again before saving.
const PAGE = 50, BODY_MAX = 40000, UNPACK_MAX = 200000, ROWS_MAX = 512;
const PER_PERSON = 20, PER_DAY = 2000; // new maps a day, from one address and in total

const CORS = {
  'Access-Control-Allow-Origin': '*',
  'Access-Control-Allow-Methods': 'GET, POST, DELETE, OPTIONS',
  'Access-Control-Allow-Headers': 'Content-Type, Authorization',
  'Access-Control-Max-Age': '86400',
};
const json = (body, status = 200) => new Response(JSON.stringify(body), {
  status, headers: { ...CORS, 'Content-Type': 'application/json', 'Cache-Control': 'no-store', 'X-Content-Type-Options': 'nosniff' },
});
class Refuse extends Error { constructor(status, message) { super(message); this.status = status; } }

async function readCapped(stream, max) {
  const reader = stream.getReader(), dec = new TextDecoder('utf-8', { fatal: true });
  let text = '', size = 0;
  for (;;) {
    const { done, value } = await reader.read();
    if (done) return text + dec.decode();
    size += value.length;
    if (size > max) { reader.cancel().catch(() => {}); throw new Refuse(413, 'That map is too big to share.'); }
    text += dec.decode(value, { stream: true });
  }
}
const toBase64Url = bytes => btoa(Array.from(bytes, c => String.fromCharCode(c)).join('')).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
const fromBase64Url = s => Uint8Array.from(atob(s.replace(/-/g, '+').replace(/_/g, '/')), c => c.charCodeAt(0));
const sha256 = async s => toBase64Url(new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(s))));

// One line of plain text: no control or text-direction characters.
const line = (x, max) => (typeof x === 'string' ? x : '')
  .replace(/[\u0000-\u001f\u007f-\u009f\u200e\u200f\u2028-\u202e\u2066-\u2069]+/g, ' ').trim().slice(0, max);

export async function checkMap(packed) {
  const m = /^DM1\.([\w-]+)$/.exec(typeof packed === 'string' ? packed : '');
  if (!m) throw new Refuse(400, 'That is not a drum map.');
  let o;
  try {
    o = JSON.parse(await readCapped(new Blob([fromBase64Url(m[1])]).stream().pipeThrough(new DecompressionStream('deflate-raw')), UNPACK_MAX));
  } catch (e) {
    if (e instanceof Refuse) throw e;
    throw new Refuse(400, 'That map is damaged or incomplete.');
  }
  const name = line(o && o.n, 80), vendor = line(o && o.d, 80), list = o && Array.isArray(o.r) ? o.r : [];
  if (!name) throw new Refuse(400, 'Give the kit a name first.');
  if (list.length > ROWS_MAX) throw new Refuse(400, 'That map has too many notes.');
  const rows = list.map(r => {
    if (!Array.isArray(r) || !Number.isInteger(r[0]) || r[0] < 0 || r[0] > 127) throw new Refuse(400, 'That map has a note outside 0 to 127.');
    const std = r[2] ? String(r[2]) : '';
    if (std && !/^[a-z0-9-]{1,60}:[a-z0-9-]{1,60}$/.test(std)) throw new Refuse(400, 'That map has a standard name that is not valid.');
    const row = [r[0], line(r[1], 120), std, r[3] ? 1 : 0];
    if (std && r[4]) row.push(1); // suggested, not yet checked
    return row;
  });
  if (!rows.some(r => r[2])) throw new Refuse(400, 'Give at least one note a standard name first.');
  const text = JSON.stringify({ n: name, d: vendor, r: rows });
  const bytes = new Uint8Array(await new Response(new Blob([text]).stream().pipeThrough(new CompressionStream('deflate-raw'))).arrayBuffer());
  return { name, vendor, packed: 'DM1.' + toBase64Url(bytes), hash: await sha256(text) };
}

const SETUP = [
  `CREATE TABLE IF NOT EXISTS maps (id INTEGER PRIMARY KEY AUTOINCREMENT, hash TEXT NOT NULL UNIQUE, map TEXT NOT NULL,
    by TEXT NOT NULL, about TEXT NOT NULL, words TEXT NOT NULL, at INTEGER NOT NULL, key_hash TEXT NOT NULL, hidden INTEGER NOT NULL DEFAULT 0)`,
  // Daily counts. "who" is a scrambled address that changes every day; old days are deleted.
  `CREATE TABLE IF NOT EXISTS posts (day INTEGER NOT NULL, who TEXT NOT NULL, n INTEGER NOT NULL, PRIMARY KEY (day, who))`,
];
const ready = new WeakMap();
function setup(db) {
  if (!ready.has(db)) ready.set(db, db.batch(SETUP.map(s => db.prepare(s))).catch(e => { ready.delete(db); throw e; }));
  return ready.get(db);
}

async function listMaps(url, db) {
  const where = ['hidden = 0'], args = [], before = Number(url.searchParams.get('before'));
  if (Number.isInteger(before) && before > 0) { where.push('id < ?'); args.push(before); }
  for (const w of (url.searchParams.get('q') || '').slice(0, 100).toLowerCase().split(/\s+/).filter(Boolean).slice(0, 6)) {
    where.push(`words LIKE ? ESCAPE '\\'`); args.push('%' + w.replace(/[\\%_]/g, '\\$&') + '%');
  }
  const { results } = await db.prepare(`SELECT id, map, by, about, at FROM maps WHERE ${where.join(' AND ')} ORDER BY id DESC LIMIT ${PAGE + 1}`).bind(...args).all();
  const maps = results.slice(0, PAGE);
  return json({ maps, next: results.length > PAGE ? maps[PAGE - 1].id : null });
}

// IPv6 homes get a whole block of addresses, so count the block (first four groups).
function person(ip) {
  if (!ip.includes(':')) return ip;
  const [head, tail] = ip.split('::'), h = head ? head.split(':') : [], t = tail ? tail.split(':') : [];
  const all = tail === undefined ? h : [...h, ...Array(Math.max(0, 8 - h.length - t.length)).fill('0'), ...t];
  return all.slice(0, 4).map(x => parseInt(x, 16) || 0).join(':');
}

async function addMap(request, env) {
  let body;
  try { body = JSON.parse(await readCapped(request.body || new Blob([]).stream(), BODY_MAX)); }
  catch (e) { if (e instanceof Refuse) throw e; throw new Refuse(400, 'That is not a drum map.'); }
  const map = await checkMap(body && body.map), by = line(body.by, 40), about = line(body.about, 500), db = env.DB;

  const same = await db.prepare('SELECT id, hidden FROM maps WHERE hash = ?').bind(map.hash).first();
  if (same) {
    if (same.hidden) throw new Refuse(410, 'This map was removed from the list.');
    return json({ id: same.id, already: true });
  }
  const now = Date.now(), day = Math.floor(now / 864e5);
  const who = await sha256([day, env.ADMIN_KEY || '', person(request.headers.get('CF-Connecting-IP') || '')].join('|'));
  const count = w => db.prepare('INSERT INTO posts (day, who, n) VALUES (?, ?, 1) ON CONFLICT (day, who) DO UPDATE SET n = n + 1 RETURNING n').bind(day, w).first();
  if ((await count(who)).n > PER_PERSON) throw new Refuse(429, `You can share ${PER_PERSON} new maps a day. Try again tomorrow.`);
  if ((await count('all')).n > PER_DAY) throw new Refuse(429, 'The list has taken all the new maps it can today. Try again tomorrow.');

  const key = toBase64Url(crypto.getRandomValues(new Uint8Array(24)));
  const words = [map.name, map.vendor, by, about].join(' ').toLowerCase();
  const added = await db.prepare('INSERT INTO maps (hash, map, by, about, words, at, key_hash) VALUES (?, ?, ?, ?, ?, ?, ?) ON CONFLICT (hash) DO NOTHING RETURNING id')
    .bind(map.hash, map.packed, by, about, words, now, await sha256(key)).first();
  await db.prepare('DELETE FROM posts WHERE day < ?').bind(day).run();
  if (!added) { // the same map arrived twice at once
    const first = await db.prepare('SELECT id FROM maps WHERE hash = ?').bind(map.hash).first();
    return json({ id: first ? first.id : null, already: true });
  }
  return json({ id: added.id, key }, 201);
}

async function removeMap(id, request, env) {
  const key = (request.headers.get('Authorization') || '').replace(/^Bearer /, '');
  if (!key) throw new Refuse(403, 'You can only remove maps you shared.');
  const given = await sha256(key);
  // The owner's removals stay on file, hidden, so the same map can't be posted again.
  if (env.ADMIN_KEY && env.ADMIN_KEY.length >= 16 && given === await sha256(env.ADMIN_KEY)) {
    const r = await env.DB.prepare('UPDATE maps SET hidden = 1 WHERE id = ? RETURNING id').bind(id).first();
    if (!r) throw new Refuse(404, 'That map is no longer in the list.');
    return json({ removed: id });
  }
  const r = await env.DB.prepare('DELETE FROM maps WHERE id = ? AND key_hash = ? AND hidden = 0 RETURNING id').bind(id, given).first();
  if (!r) throw new Refuse(403, 'You can only remove maps you shared.');
  return json({ removed: id });
}

export default {
  async fetch(request, env) {
    try {
      const url = new URL(request.url), one = /^\/maps\/(\d{1,15})$/.exec(url.pathname);
      if (request.method === 'OPTIONS') return new Response(null, { status: 204, headers: CORS });
      if (url.pathname === '/maps' && request.method === 'GET') { await setup(env.DB); return await listMaps(url, env.DB); }
      if (url.pathname === '/maps' && request.method === 'POST') { await setup(env.DB); return await addMap(request, env); }
      if (one && request.method === 'DELETE') { await setup(env.DB); return await removeMap(Number(one[1]), request, env); }
      throw new Refuse(404, 'Not found.');
    } catch (e) {
      if (e instanceof Refuse) return json({ error: e.message }, e.status);
      console.error(e);
      return json({ error: 'The shared list is not working just now. Try again later.' }, 500);
    }
  },
};
