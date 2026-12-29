// firmware/beat_uno/beat.h와 한 점도 다르지 않게 옮긴 것. 두 쪽을 고치면 test/beat.test.js로 견준다
// tiny: 배열 없이 24바이트로 하는 방식(BEAT_TINY)
function Beat(K, BITS, tiny = false) {
  const FS = Math.floor(360 / K), MS = t => Math.floor((t * FS + 500) / 1000), S = Math.max(MS(20), 1), L = Math.max(MS(95), 3), W = Math.max(MS(170), 2), OFF = (L - S) >> 1, DELAY = MS(tiny ? 31 : 117), TQ = tiny ? 10 : 7, x = new Uint16Array(L), w = new Uint16Array(W), cap = v => Math.min(v, 65535); let sl = 0, sw = 0, ss = 0, n = 0, i = 0, j = 0, top = 0, st = 0, spk = 0, npk = 0, since = 0, rr = Math.floor(8 * FS * 8 / 10), last = 0, miss = 0, sm = 0, slow = 0, hill = 0; const thr = () => npk + (Math.max(spk - npk, 0) * TQ >> 4);
  const take = (h, ago) => { const gap = since - ago; spk = (spk * 7 + h) >> 3; last = h; if (gap < MS(2000)) rr = rr - (rr >> 3) + gap; since = ago; miss = 0; return ago + DELAY; };
  // 한 점을 넣는다. 박동을 찾으면 1 + 몇 점 전, 아니면 0
  function push(q) {
    let m; if (tiny) { const u = q << (11 - BITS) << 4; if (!n) slow = u; slow += (u - slow) >> 1; hill += (Math.abs(u - slow) - hill) >> 3; m = hill; } else {
    const old = x[i]; if (!n) { x.fill(q); sl = q * L; ss = q * S; } else { sl += q - old; const a = i >= OFF ? i - OFF : i + L - OFF, c = a >= S ? a - S : a + L - S; x[i] = q; ss += x[a] - x[c]; } i = i + 1 === L ? 0 : i + 1;
    const v = Math.floor(Math.abs(ss * L - sl * S) * (1 << (11 - BITS)) * 4 / (L * S)) & 65535; sw += v - w[j]; w[j] = v; j = j + 1 === W ? 0 : j + 1; m = cap(Math.floor(sw * 4 / W)); }
    if (n < 65535) n++; if (since < 60000) since++; if (sm < 60000) sm++; st++; if (n < MS(300)) return 0;
    if (n < MS(2300)) { if (m > spk) spk = m; npk = spk >> 3; if (n + 1 === MS(2300)) spk -= spk >> 2; since = 0; return 0; }
    if (m > top) { top = m; st = 0; return 0; } let out = 0;
    if (top && (m < top >> 1 || st > MS(200))) { const h = top, ago = st, gap = since > ago ? since - ago : 0, t = thr(); top = 0; if (h > t && gap > MS(200) && !(gap < MS(360) && h < last >> 1)) out = 1 + take(h, ago); else if (gap > MS(200)) { npk = (npk * 7 + Math.min(h, spk)) >> 3; if (h > miss && gap > MS(360)) { miss = h; sm = ago; } } }
    if (!out && miss && since > (rr * 27 >> 7)) { if (miss > thr() >> 1) out = 1 + take(miss, sm); else miss = 0; }
    if (since > MS(3000)) spk -= spk >> 7; return out;
  }
  return { push, bpm: () => { const r = rr >> 3; return r ? Math.min(250, Math.floor((60 * FS + (r >> 1)) / r)) : 0; } };
}
// 360Hz 11비트를 낮춘 속도와 비트로 바꾼 것(가로 K점의 평균을 잘라 낸 값)
function lower(x, K, BITS, gain = 1) { const n = Math.floor(x.length / K), o = new Uint16Array(n); for (let t = 0; t < n; t++) { let s = 0; for (let k = 0; k < K; k++) s += x[t * K + k]; o[t] = Math.min(2047, Math.max(0, (Math.trunc((s + (K >> 1)) / K) - 1024) * gain + 1024)) >> (11 - BITS); } return o; }
if (typeof module !== 'undefined') module.exports = { Beat, lower };
