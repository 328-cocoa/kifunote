/* 棋譜 Note の Service Worker（GitHub 版だけ）。
   - ふだんはネットの新しいほうを使い、つながらない・遅すぎるときだけ、端末の控えを出す
   - アプリの控え（kn-shell）と Sensei の控え（kn-sensei-*）は index.html が置く。ここは出すだけ
   - sw.js?coi=1 で登録すると、Othello Sensei に必要な COOP/COEP ヘッダーも付ける
     （やり方は coi-serviceworker v0.1.7 © Guido Zuidhof and contributors, MIT を参考にした） */
const COI = new URL(self.location.href).searchParams.get('coi') === '1';
const HOME = self.registration.scope, GUIDE = HOME + 'guide.html';

self.addEventListener('install', () => self.skipWaiting());
self.addEventListener('activate', e => e.waitUntil(self.clients.claim()));

function dress(r) {
  if (!COI || r.status === 0) return r;
  const h = new Headers(r.headers);
  h.set('Cross-Origin-Embedder-Policy', 'require-corp');
  h.set('Cross-Origin-Resource-Policy', 'cross-origin');
  h.set('Cross-Origin-Opener-Policy', 'same-origin');
  return new Response(r.body, { status: r.status, statusText: r.statusText, headers: h });
}
const wait = ms => new Promise(ok => setTimeout(ok, ms));
const sorry = () => new Response(`<!DOCTYPE html><html lang="ja"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><title>棋譜 Note</title>
<body style="margin:0;min-height:100vh;display:grid;place-items:center;background:#eaf6f1;color:#24443a;font:16px/1.8 -apple-system,sans-serif;text-align:center"><div style="padding:24px"><p style="font-size:40px;margin:0">📴</p><p><b>いまは、ネットに<br>つながっていません</b></p><p>一度ネットにつないで開くと、<br>次から電波がなくても開けます。</p><p><a href="./" style="display:inline-block;padding:12px 22px;border-radius:999px;background:#1b7f5a;color:#fff;font-weight:700;text-decoration:none">棋譜 Note を開く</a></p></div>`,
  { status: 503, headers: { 'content-type': 'text/html; charset=utf-8' } });

// ページ: ネットから最後まで受け取れたらそれを、だめなら控えを出す。控えがなければネットを待つ
async function page(e, key, ms) {
  const kept = await caches.match(key);
  const net = fetch(e.request).then(async r => {
    if (!kept || !r.ok) return r;
    return new Response(await r.blob(), { status: r.status, statusText: r.statusText, headers: r.headers });
  });
  net.catch(() => {});
  try {
    const r = await (kept ? Promise.race([net, wait(ms)]) : net);
    if (r && (r.ok || r.status === 0 || !kept)) return r;
  } catch (_) {}
  return kept || sorry();
}
async function guide(e) {
  const r = await page(e, GUIDE, 8000);
  if (r.ok && !r.headers.has('x-kn')) { // ネットから来たものだけ控える
    const h = new Headers(r.headers), c = r.clone(); h.set('x-kn', '1');
    e.waitUntil(caches.open('kn-guide').then(k => k.put(GUIDE, new Response(c.body, { headers: h }))).catch(() => {}));
  }
  return r;
}
// 文字の形（Google Fonts）: 控えがあればすぐ出す。一覧（CSS）は裏で新しくしておく
async function font(e, css) {
  const c = await caches.open('kn-font'), kept = await c.match(e.request.url);
  const get = async () => { const r = await fetch(e.request); if (r.ok) await c.put(e.request.url, r.clone()).catch(() => {}); return r; };
  if (!kept) return get();
  if (css) e.waitUntil(get().catch(() => {}));
  return kept;
}

self.addEventListener('fetch', e => {
  const r = e.request;
  if (r.method !== 'GET' || (r.cache === 'only-if-cached' && r.mode !== 'same-origin')) return;
  const u = new URL(r.url), at = u.origin + u.pathname;
  let p;
  if (r.mode === 'navigate' && (at === HOME || at === HOME + 'index.html')) p = page(e, HOME, u.searchParams.has('v') ? 15000 : 4000); // ?v= は「更新する」
  else if (r.mode === 'navigate' && at === GUIDE) p = guide(e);
  else if (u.hostname === 'fonts.googleapis.com' || u.hostname === 'fonts.gstatic.com') p = font(e, u.hostname === 'fonts.googleapis.com');
  else if (COI) p = /\/sensei_wasm_generated\.(js|wasm|data)$/.test(at) ? fetch(r).catch(async x => { const k = await caches.match(at); if (k) return k; throw x; }) : fetch(r);
  else return;
  e.respondWith(p.then(dress));
});
