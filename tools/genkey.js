// Makes src/apkkey.h from cert.der and key.der (run from project root)
const fs = require('fs');
function tlv(b, o) {
  const tag = b[o]; let l = b[o + 1], h = 2;
  if (l & 0x80) { const n = l & 0x7f; l = 0; for (let i = 0; i < n; i++) l = (l << 8) | b[o + 2 + i]; h = 2 + n; }
  return { tag, start: o, hdr: h, len: l, end: o + h + l, body: b.slice(o + h, o + h + l), full: b.slice(o, o + h + l) };
}
function kids(b, t) { const r = []; let o = t.start + t.hdr; while (o < t.end) { const k = tlv(b, o); r.push(k); o = k.end; } return r; }
const cert = fs.readFileSync('build/keytmp/cert.der');
const key = fs.readFileSync('build/keytmp/key.der');
const c = tlv(cert, 0);
const tbs = kids(cert, c)[0];
const tk = kids(cert, tbs);
let i = 0; if (tk[0].tag === 0xa0) i = 1;
const serial = tk[i], issuer = tk[i + 2];
let kk = kids(key, tlv(key, 0)); if (kk.length === 3 && kk[1].tag === 0x30) { const inner = kk[2].body; kk = kids(inner, tlv(inner, 0)); }
const n = kk[1].body, d = kk[3].body;
function pad(x, n) { while (x.length > 1 && x[0] === 0) x = x.slice(1); const r = Buffer.alloc(n); x.copy(r, n - x.length); return r; }
const N = pad(n, 256), D = pad(d, 256);
if (N.length !== 256 || D.length !== 256) throw new Error('key too big');
function arr(name, b) {
  const lines = [];
  for (let o = 0; o < b.length; o += 16) lines.push('  ' + Array.from(b.slice(o, o + 16)).map(x => '0x' + x.toString(16).padStart(2, '0')).join(','));
  return 'static const unsigned char ' + name + '[' + b.length + '] = {\n' + lines.join(',\n') + '\n};\n';
}
let out = '/* APK signing key for compiled apps (Android debug key). Made by tools/genkey.js */\n';
out += arr('APK_CERT', cert) + arr('APK_SERIAL', serial.full) + arr('APK_ISSUER', issuer.full) + arr('APK_N', N) + arr('APK_D', D);
fs.writeFileSync('src/apkkey.h', out);
console.log('wrote src/apkkey.h', cert.length, serial.full.length, issuer.full.length, n.length, d.length);
