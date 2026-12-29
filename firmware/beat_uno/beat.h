// 심전도에서 박동을 찾는 정수 계산. 우노와 PC가 이 파일을 함께 쓴다. 소수와 큰 배열을 쓰지 않는다
// BEAT_K: 360Hz를 몇 분의 1로 낮췄는가(1이면 360Hz), BEAT_BITS: 한 점을 몇 비트로 적었는가(11이면 원본)
#ifndef BEAT_H
#define BEAT_H
#include <stdint.h>
#ifndef BEAT_K
#define BEAT_K 2
#endif
#ifndef BEAT_BITS
#define BEAT_BITS 8
#endif
#ifndef MS_SHORT
#define MS_SHORT 20
#endif
#ifndef MS_LONG
#define MS_LONG 95
#endif
#ifndef MS_WIN
#define MS_WIN 170
#endif
#if defined(BEAT_TINY) && !defined(THR_Q)
#define THR_Q 10
#endif
#ifndef THR_Q
#define THR_Q 7          // 문턱 = 잡음 + (박동 - 잡음) × THR_Q/16
#endif
#if defined(BEAT_TINY) && !defined(MS_DELAY)
#define MS_DELAY 31
#endif
#ifndef MS_DELAY
#define MS_DELAY 117     // 찾은 때에서 빼는 고정 지연. 튜닝용 기록에서 맞췄다
#endif
#ifndef T_SLOW
#define T_SLOW 1
#endif
#ifndef T_HILL
#define T_HILL 3
#endif
#define BEAT_FS (360 / BEAT_K)
#define MS(t) ((uint16_t)(((uint32_t)(t) * BEAT_FS + 500) / 1000))
#define AT_LEAST(a, b) ((a) > (b) ? (a) : (b))
enum { N_S = AT_LEAST(MS(MS_SHORT), 1), N_L = AT_LEAST(MS(MS_LONG), 3), N_W = AT_LEAST(MS(MS_WIN), 2), N_OFF = (N_L - N_S) / 2 };
#if BEAT_BITS <= 8
typedef uint8_t raw_t;
#else
typedef uint16_t raw_t;
#endif
typedef struct __attribute__((packed)) {
#ifdef BEAT_TINY
  uint16_t slow, hill;
#else
  raw_t x[N_L];          // 지난 신호. 천천히 변하는 바탕을 빼는 데 쓴다
  uint16_t w[N_W];       // 지난 세기. 더해서 언덕 하나로 만든다
  uint32_t sum_l, sum_w; uint16_t sum_s;  // 더한 값
  uint8_t i, j;
#endif
  uint16_t n;                    // 시작한 뒤 지난 점(가득 차면 멈춤)
  uint16_t top, since_top;       // 지금 오르는 언덕의 꼭대기와 그 뒤로 지난 점
  uint16_t spk, npk;             // 박동과 잡음의 보통 높이
  uint16_t since, rr, last;      // 지난 박동 뒤로 지난 점, 박동 사이의 평균(×8), 지난 박동의 높이
  uint16_t miss, since_miss;     // 문턱을 못 넘은 가장 큰 언덕과 그 뒤로 지난 점
} beat_t;
static void beat_init(beat_t *b) { uint8_t *p = (uint8_t *)b; for (uint16_t k = 0; k < sizeof *b; k++) p[k] = 0; b->rr = (uint16_t)(8UL * BEAT_FS * 8 / 10); }
static inline uint16_t cap(uint32_t v) { return v > 65535UL ? 65535U : (uint16_t)v; }
static uint16_t beat_take(beat_t *b, uint16_t height, uint16_t ago) {  // 박동으로 정한다. 돌려주는 값은 몇 점 전이었는지
  uint16_t gap = b->since - ago; b->spk = (uint16_t)(((uint32_t)b->spk * 7 + height) >> 3); b->last = height;
  if (gap < MS(2000)) b->rr = (uint16_t)(b->rr - (b->rr >> 3) + gap); b->since = ago; b->miss = 0; return ago + MS(MS_DELAY);
}
// 한 점을 넣는다. 박동을 찾으면 1 + (몇 점 전이었는지), 아니면 0
static uint16_t beat_push(beat_t *b, uint16_t q) {
  uint16_t m;
#ifdef BEAT_TINY  // 배열 없이: 지금 값에서 느리게 따라가는 값을 빼고, 그 크기를 다시 천천히 따라간다. 모두 16배로 적는다
  { const uint16_t u = (uint16_t)(q << (11 - BEAT_BITS)) << 4; if (b->n == 0) b->slow = u;
    b->slow += ((int32_t)u - b->slow) >> T_SLOW; int32_t y = (int32_t)u - b->slow; if (y < 0) y = -y; b->hill += (y - (int32_t)b->hill) >> T_HILL; m = b->hill; }
#else
  uint8_t i = b->i; const uint16_t old = b->x[i];
  if (b->n == 0) { for (uint8_t k = 0; k < N_L; k++) b->x[k] = (raw_t)q; b->sum_l = (uint32_t)q * N_L; b->sum_s = q * N_S; }
  else { b->sum_l += q; b->sum_l -= old; }
  // 짧은 평균은 긴 창의 한가운데에 둔다
  { uint8_t a = i >= N_OFF ? i - N_OFF : i + N_L - N_OFF, c = a >= N_S ? a - N_S : a + N_L - N_S; if (b->n) { b->x[i] = (raw_t)q; b->sum_s += b->x[a]; b->sum_s -= b->x[c]; } }
  b->i = i + 1 == N_L ? 0 : i + 1;
  int32_t y = (int32_t)((uint32_t)b->sum_s * N_L) - (int32_t)(b->sum_l * N_S); if (y < 0) y = -y;
  uint16_t v = (uint16_t)((((uint32_t)y << (11 - BEAT_BITS)) * 4) / (N_L * N_S));  // 1이 약 1.2마이크로볼트
  uint8_t j = b->j; b->sum_w += v; b->sum_w -= b->w[j]; b->w[j] = v; b->j = j + 1 == N_W ? 0 : j + 1;
  m = cap(b->sum_w * 4 / N_W);
#endif
  if (b->n < 65535U) b->n++; if (b->since < 60000U) b->since++; if (b->since_miss < 60000U) b->since_miss++; b->since_top++;
  if (b->n < MS(300)) return 0;
  if (b->n < MS(2300)) { if (m > b->spk) b->spk = m; b->npk = b->spk >> 3; if (b->n + 1 == MS(2300)) b->spk -= b->spk >> 2; b->since = 0; return 0; }  // 처음 2초는 높이만 익힌다
  if (m > b->top) { b->top = m; b->since_top = 0; return 0; }
  uint16_t out = 0;
  // 꼭대기에서 절반으로 내려오거나 0.2초가 지나면 언덕 하나가 끝났다
  if (b->top && (m < b->top >> 1 || b->since_top > MS(200))) {
    uint16_t h = b->top, ago = b->since_top, thr = b->npk + (uint16_t)((uint32_t)(b->spk > b->npk ? b->spk - b->npk : 0) * THR_Q >> 4), gap = b->since > ago ? b->since - ago : 0; b->top = 0;
    if (h > thr && gap > MS(200) && !(gap < MS(360) && h < b->last >> 1)) out = 1 + beat_take(b, h, ago);
    else if (gap > MS(200)) { b->npk = (uint16_t)(((uint32_t)b->npk * 7 + (h < b->spk ? h : b->spk)) >> 3); if (h > b->miss && gap > MS(360)) { b->miss = h; b->since_miss = ago; } }
  } else if (b->top && m < b->top) { /* 내려오는 중 */ }
  // 한참 박동이 없으면 놓친 것 가운데 가장 큰 언덕을 다시 본다
  if (!out && b->miss && b->since > (uint16_t)(((uint32_t)b->rr * 27) >> 7)) { uint16_t thr = b->npk + (uint16_t)((uint32_t)(b->spk > b->npk ? b->spk - b->npk : 0) * THR_Q >> 4); if (b->miss > thr >> 1) out = 1 + beat_take(b, b->miss, b->since_miss); else b->miss = 0; }
  // 아주 오래 없으면 문턱을 스스로 낮춘다
  if (b->since > MS(3000)) { b->spk -= b->spk >> 7; }
  return out;
}
static uint8_t beat_bpm(const beat_t *b) { uint16_t r = b->rr >> 3; return r ? (uint8_t)((60UL * BEAT_FS + r / 2) / r > 250 ? 250 : (60UL * BEAT_FS + r / 2) / r) : 0; }
#endif
