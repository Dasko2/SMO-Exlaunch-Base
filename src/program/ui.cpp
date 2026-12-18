#include "ui.hpp"
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "core.hpp"
#include "game_api.hpp"
#include "imgui.h"
#include "pad.hpp"

namespace sd::ui {
using namespace core;
namespace {
constexpr float PI = 3.14159265f;
enum class Mode { None, Shop, Debug };
Mode mode = Mode::None;
u32 prevEff = 0;
bool prevDpadUp = false;
bool releaseWait = false;   // après fermeture d'un menu : touches masquées jusqu'à leur relâchement
bool onEntry = false;       // curseur sur l'entrée « Menu debug » du menu pause

// ------------------------------------------------------------------ style « menus Odyssey »
constexpr ImU32 kInk = IM_COL32(45, 42, 52, 255), kRed = IM_COL32(225, 35, 45, 255), kYellow = IM_COL32(255, 205, 20, 255);
constexpr ImU32 kWhite = IM_COL32(255, 255, 255, 255);

float K() { return ImGui::GetIO().DisplaySize.y / 720.f; }   // échelle (la mise en page est pensée en 1280x720)
float textW(float sz, const char* t) { return ImGui::GetFont()->CalcTextSizeA(sz, FLT_MAX, 0.f, t).x; }
void text(ImDrawList* dl, float sz, ImVec2 p, ImU32 col, const char* t, bool shadow = true) {
  if (shadow) dl->AddText(ImGui::GetFont(), sz, ImVec2(p.x + 2, p.y + 2), IM_COL32(0, 0, 0, 150), t);
  dl->AddText(ImGui::GetFont(), sz, p, col, t);
}
void textC(ImDrawList* dl, float sz, float cx, float y, ImU32 col, const char* t, bool shadow = true) {
  text(dl, sz, ImVec2(cx - textW(sz, t) * .5f, y), col, t, shadow);
}
void fitC(ImDrawList* dl, float sz, float minSz, float maxW, float cx, float y, ImU32 col, const char* t, bool shadow = true) {
  float w = textW(sz, t);
  if (w > maxW) { sz *= maxW / w; if (sz < minSz) sz = minSz; }
  textC(dl, sz, cx, y + (0.f), col, t, shadow);
}
void shortLabel(char* out, size_t n, const char* s, int maxChars) {   // coupe proprement en UTF-8
  int chars = 0; size_t o = 0;
  for (const char* p = s; *p; ) {
    size_t len = ((unsigned char)*p >= 0xF0) ? 4 : ((unsigned char)*p >= 0xE0) ? 3 : ((unsigned char)*p >= 0xC0) ? 2 : 1;
    if (chars == maxChars) { if (o + 1 < n) out[o++] = '.'; break; }
    if (o + len >= n) break;
    memcpy(out + o, p, len); o += len; p += len; ++chars;
  }
  out[o] = 0;
}
ImU32 tierColor(int t) { static const ImU32 c[] = {IM_COL32(70, 200, 90, 255), IM_COL32(240, 150, 30, 255), IM_COL32(230, 60, 60, 255)}; return c[t]; }
void capIcon(ImDrawList* dl, ImVec2 c) {                       // petite casquette rouge devant l'élément choisi
  dl->PathArcTo(c, 13.f, PI, 2 * PI, 16); dl->PathFillConvex(kRed);
  dl->AddRectFilled(ImVec2(c.x - 15, c.y - 1), ImVec2(c.x + 18, c.y + 5), kRed, 3.f);
}
void keyGlyph(ImDrawList* dl, ImVec2 c, const char* letter) {  // pastille de bouton (A, B, L…)
  dl->AddCircleFilled(c, 14.f, kInk, 24);
  ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(20.f, FLT_MAX, 0.f, letter);
  dl->AddText(ImGui::GetFont(), 20.f, ImVec2(c.x - ts.x * .5f, c.y - ts.y * .5f), kWhite, letter);
}
void footer(const char* const* letters, const char* const* labels, int n) {   // bandeau blanc + filet jaune, comme le jeu
  ImGuiIO& io = ImGui::GetIO();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  float W = io.DisplaySize.x, H = io.DisplaySize.y;
  dl->AddRectFilled(ImVec2(0, H - 58), ImVec2(W, H), IM_COL32(250, 248, 240, 238));
  dl->AddRectFilled(ImVec2(0, H - 61), ImVec2(W, H - 58), kYellow);
  float x = W - 40, cy = H - 29;
  for (int i = n - 1; i >= 0; --i) {
    float w = textW(24.f, labels[i]);
    x -= w;
    dl->AddText(ImGui::GetFont(), 24.f, ImVec2(x, cy - 13), kInk, labels[i]);
    x -= 24; keyGlyph(dl, ImVec2(x, cy), letters[i]); x -= 14 + 36;
  }
}
void coinIcon(ImDrawList* dl, ImVec2 c, float r) {
  dl->AddCircleFilled(c, r, IM_COL32(200, 130, 0, 255), 24);
  dl->AddCircleFilled(c, r * .84f, kYellow, 24);
  dl->AddCircleFilled(c, r * .52f, IM_COL32(255, 232, 110, 255), 20);
  dl->AddRectFilled(ImVec2(c.x - r * .12f, c.y - r * .4f), ImVec2(c.x + r * .12f, c.y + r * .4f), IM_COL32(200, 130, 0, 255), 2.f);
}
void star(ImDrawList* dl, ImVec2 c, float r, ImU32 col) {
  ImVec2 p[10];
  for (int i = 0; i < 10; ++i) { float a = -PI / 2 + i * PI / 5, rr = (i & 1) ? r * .45f : r; p[i] = ImVec2(c.x + cosf(a) * rr, c.y + sinf(a) * rr); }
  for (int i = 0; i < 10; ++i) dl->AddTriangleFilled(c, p[i], p[(i + 1) % 10], col);
}
void dim(int alpha) {
  ImGuiIO& io = ImGui::GetIO();
  ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), io.DisplaySize, IM_COL32(0, 0, 0, alpha));
}
void pill(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 fill) {   // pastille arrondie avec ombre
  dl->AddRectFilled(ImVec2(a.x + 2, a.y + 4), ImVec2(b.x + 2, b.y + 4), IM_COL32(0, 0, 0, 90), (b.y - a.y) * .5f);
  dl->AddRectFilled(a, b, fill, (b.y - a.y) * .5f);
}
void title(ImDrawList* dl, const char* t, float k) {
  const float W = ImGui::GetIO().DisplaySize.x;
  text(dl, 48.f * k, ImVec2(W * .07f, 34.f * k), kWhite, t);
  dl->AddRectFilled(ImVec2(W * .07f, 92.f * k), ImVec2(W * .07f + 120.f * k, 97.f * k), kYellow, 3.f);
}

// ------------------------------------------------------------------ roue : une seule roue, chaque case = un bonus + un malus
struct Pair { int bonus; int item; };   // item = -1 : épargné
constexpr int kN = 8;
constexpr float kSpinDur = 8.5f, kHoldDur = 3.4f;
Batch batch; int cur = 0; bool anim = false;
Pair sl[kN]; int target = 0; int lastIdx = -1;
float rotEnd = 0, spinT = 0, holdT = 0, tickT = 0, clockT = 0;
u32 spinCount = 0;

u32 hash(u32 x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
bool samePair(const Pair& a, const Pair& b) { return a.bonus == b.bonus && a.item == b.item; }

void armWheel() {
  const DrawResult& r = batch.r[cur];
  const Pair real{r.bonus, r.spared ? -1 : r.item};
  u32 seed = hash((u32)r.bonus * 131u + (u32)(r.item + 1) * 17u + (u32)cur * 7u + (++spinCount) * 2654435761u);
  target = (int)(seed % kN);
  for (int i = 0; i < kN; ++i) {
    if (i == target) { sl[i] = real; continue; }
    Pair p = real;
    for (u32 t = 0; t < 12; ++t) {                                   // fausses cases : combinaisons plausibles, jamais identiques
      u32 h = hash(seed + (u32)i * 977u + t * 131u);
      p.bonus = (int)(h % BonusCount);
      int it = (int)((h >> 8) % (ItemCount + 3)); p.item = it >= ItemCount ? -1 : it;
      bool dup = samePair(p, real);
      for (int j = 0; j < i; ++j) if (j != target && samePair(p, sl[j])) dup = true;
      if (!dup) break;
    }
    sl[i] = p;
  }
  const float wid = 2 * PI / kN;
  u32 j = hash(seed ^ 0x9e3779b9u);
  float jit = ((j & 0xff) / 255.f - .5f) * .8f * wid;                // l'aiguille s'arrête près d'une case voisine : suspense
  float theta = target * wid + wid * .5f + jit;
  float base = fmodf(-PI / 2 - theta, 2 * PI); if (base < 0) base += 2 * PI;
  rotEnd = base + 10 * 2 * PI;                                       // 10 tours
  spinT = holdT = 0; lastIdx = -1; tickT = 0;
}
float rotAt(float t) {
  float u = t / kSpinDur; u = u < 0 ? 0 : (u > 1 ? 1 : u);
  float inv = 1 - u; return rotEnd * (1 - inv * inv * inv);          // ralentit longuement : les dernières cases défilent une à une
}
int indexUnder(float rot) {
  float a = fmodf(-PI / 2 - rot, 2 * PI); if (a < 0) a += 2 * PI;
  int i = (int)(a / (2 * PI / kN)); return i >= kN ? kN - 1 : i;
}
void startBatch(const Batch& b) { batch = b; cur = 0; anim = true; setAnimActive(true); armWheel(); }

void drawAnim(float dt) {
  clockT += dt;
  const bool spinning = spinT < kSpinDur;
  if (spinning) { spinT += dt; if (spinT > kSpinDur) spinT = kSpinDur; } else holdT += dt;
  if (tickT > 0) tickT -= dt;
  const bool done = spinT >= kSpinDur;
  const DrawResult& r = batch.r[cur];
  const float rot = rotAt(spinT);
  const int under = indexUnder(rot);
  if (under != lastIdx) { if (lastIdx >= 0 && !done) { tickT = .14f; game::playTick(); } lastIdx = under; }

  ImGuiIO& io = ImGui::GetIO();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  const float k = K(), W = io.DisplaySize.x, H = io.DisplaySize.y;
  dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), IM_COL32(8, 10, 24, 205));
  char buf[96];

  // titre
  if (batch.n > 1) snprintf(buf, sizeof(buf), "Lune obtenue  %d / %d", cur + 1, batch.n); else snprintf(buf, sizeof(buf), "Lune obtenue");
  text(dl, 44.f * k, ImVec2(W * .07f, 30.f * k), kWhite, buf);
  dl->AddRectFilled(ImVec2(W * .07f, 86.f * k), ImVec2(W * .07f + 120.f * k, 91.f * k), kYellow, 3.f);

  // roue
  const ImVec2 c(W * .33f, H * .56f);
  const float R = H * .33f;
  dl->AddCircleFilled(ImVec2(c.x + 4, c.y + 8), R + 22.f * k, IM_COL32(0, 0, 0, 120), 64);
  dl->AddCircleFilled(c, R + 20.f * k, IM_COL32(32, 30, 48, 255), 64);
  for (int i = 0; i < 24; ++i) {                                     // ampoules du pourtour, qui clignotent
    float a = i * 2 * PI / 24;
    bool on = done ? (((int)(clockT * 5.f) + i) & 1) == 0 : (((int)(clockT * 10.f) + i) % 3) == 0;
    dl->AddCircleFilled(ImVec2(c.x + cosf(a) * (R + 10.f * k), c.y + sinf(a) * (R + 10.f * k)), 5.f * k, on ? kYellow : IM_COL32(110, 90, 30, 255), 12);
  }
  const float wid = 2 * PI / kN;
  for (int i = 0; i < kN; ++i) {
    float a0 = rot + i * wid, a1 = a0 + wid, am = (a0 + a1) * .5f;
    bool win = done && i == target;
    ImU32 col = win ? IM_COL32(255, 232, 120, 255) : ((i & 1) ? IM_COL32(40, 48, 92, 255) : IM_COL32(58, 68, 120, 255));
    dl->PathLineTo(c); dl->PathArcTo(c, R, a0, a1, 20); dl->PathFillConvex(col);
    dl->AddLine(c, ImVec2(c.x + cosf(a0) * R, c.y + sinf(a0) * R), IM_COL32(255, 255, 255, 70), 2.f);
    char b1[40], b2[40], l1[48], l2[48];
    shortLabel(b1, sizeof(b1), kBonus[sl[i].bonus].label, 11);
    shortLabel(b2, sizeof(b2), sl[i].item < 0 ? "Épargné" : kItems[sl[i].item].label, 11);
    snprintf(l1, sizeof(l1), "+ %s", b1); snprintf(l2, sizeof(l2), "- %s", b2);
    const float fs = 17.f * k, rr = R * .64f;
    ImVec2 p(c.x + cosf(am) * rr, c.y + sinf(am) * rr);
    text(dl, fs, ImVec2(p.x - textW(fs, l1) * .5f, p.y - fs - 1), win ? IM_COL32(10, 90, 30, 255) : IM_COL32(150, 255, 170, 255), l1, !win);
    text(dl, fs, ImVec2(p.x - textW(fs, l2) * .5f, p.y + 1), win ? IM_COL32(160, 20, 30, 255) : IM_COL32(255, 150, 150, 255), l2, !win);
  }
  dl->AddCircle(c, R, kWhite, 64, 4.f);
  dl->AddCircleFilled(c, 30.f * k, IM_COL32(32, 30, 48, 255), 32);
  dl->AddCircleFilled(c, 22.f * k, kRed, 32);
  if (done) dl->AddCircle(c, R + 3.f, IM_COL32(255, 255, 255, (int)(140 + 100 * sinf(clockT * 8.f))), 64, 5.f);   // halo de la case gagnante
  { // aiguille (elle sursaute à chaque case qui passe)
    float tilt = tickT > 0 ? sinf(tickT / .14f * PI) * .22f : 0.f;
    ImVec2 tip(c.x, c.y - R + 16.f * k);
    ImVec2 l(c.x - 16.f * k, c.y - R - 26.f * k), rt(c.x + 16.f * k, c.y - R - 26.f * k);
    auto rotP = [&](ImVec2 q) { float s = sinf(tilt), cs = cosf(tilt), dx = q.x - c.x, dy = q.y - (c.y - R); return ImVec2(c.x + dx * cs - dy * s, (c.y - R) + dx * s + dy * cs); };
    dl->AddTriangleFilled(rotP(ImVec2(l.x + 2, l.y + 3)), rotP(ImVec2(rt.x + 2, rt.y + 3)), rotP(ImVec2(tip.x + 2, tip.y + 3)), IM_COL32(0, 0, 0, 120));
    dl->AddTriangleFilled(rotP(l), rotP(rt), rotP(tip), kRed);
    dl->AddTriangle(rotP(l), rotP(rt), rotP(tip), kWhite, 3.f);
  }

  // panneau de droite : ce que l'aiguille désigne, puis le résultat
  const float px = W * .62f, pw = W * .31f, ph = 150.f * k;
  const Pair now = sl[under];
  for (int row = 0; row < 2; ++row) {
    const bool bonusRow = row == 0;
    const float y0 = H * .27f + row * (ph + 26.f * k);
    ImVec2 a(px, y0), b(px + pw, y0 + ph);
    ImU32 band = bonusRow ? IM_COL32(60, 190, 90, 255) : IM_COL32(225, 60, 60, 255);
    dl->AddRectFilled(ImVec2(a.x + 3, a.y + 5), ImVec2(b.x + 3, b.y + 5), IM_COL32(0, 0, 0, 100), 16.f);
    dl->AddRectFilled(a, b, band, 16.f);                               // liseré de couleur à gauche
    dl->AddRectFilled(ImVec2(a.x + 16.f * k, a.y), b, done ? IM_COL32(252, 250, 242, 255) : IM_COL32(40, 42, 66, 235), 16.f);
    text(dl, 22.f * k, ImVec2(a.x + 36.f * k, a.y + 14.f * k), done ? band : IM_COL32(190, 195, 220, 255), bonusRow ? "BONUS" : "MALUS", false);
    const char* val; char tmp[96];
    if (bonusRow) {
      val = kBonus[done ? r.bonus : now.bonus].label;
      if (done && (r.bonus == B_Jackpot || r.bonusSecond)) { snprintf(tmp, sizeof(tmp), "%s  +50", val); val = tmp; }
    } else {
      int it = done ? (r.spared ? -1 : r.item) : now.item;
      val = it < 0 ? "Épargné" : kItems[it].label;
      if (done && r.shielded) { snprintf(tmp, sizeof(tmp), "%s (bouclier)", val); val = tmp; }
    }
    ImU32 vc = done ? kInk : IM_COL32(255, 255, 255, 190);
    fitC(dl, 38.f * k, 18.f * k, pw - 60.f * k, (a.x + b.x) * .5f + 10.f * k, a.y + 58.f * k, vc, val, !done);
    if (!bonusRow && done && !r.spared && !r.shielded) {              // étoiles = palier du malus
      for (int q = 0; q <= kItems[r.item].tier; ++q) star(dl, ImVec2(a.x + 48.f * k + q * 26.f * k, b.y - 22.f * k), 10.f * k, tierColor(kItems[r.item].tier));
    }
  }
  if (!done) { int d = ((int)(clockT * 3.f)) % 4; snprintf(buf, sizeof(buf), "La roue tourne%.*s", d, "..."); textC(dl, 24.f * k, px + pw * .5f, H * .27f + 2 * (ph + 26.f * k) + 6.f * k, IM_COL32(255, 235, 140, 255), buf); }

  if (done && holdT >= kHoldDur) {
    if (++cur >= batch.n) { anim = false; setAnimActive(false); } else armWheel();
  }
}

// ------------------------------------------------------------------ boutique
int lostList[64], nl = 0;
int page = 0, sel = 0, rowOff = 0, dbgOff = 0;
void buildLost() {
  nl = 0;
  for (int t = 0; t < TierCount; ++t)
    for (int i = 0; i < ItemCount; ++i) if (isLost(i) && kItems[i].tier == t) lostList[nl++] = i;
}
void clampSel(int total) { if (sel >= total) sel = total - 1; if (sel < 0) sel = 0; }

void shopCard(ImDrawList* dl, ImVec2 a, ImVec2 b, int it, bool selected, float k) {
  const int t = kItems[it].tier;
  const float cx = (a.x + b.x) * .5f, w = b.x - a.x, h = b.y - a.y;
  if (selected) {
    dl->AddRectFilled(ImVec2(a.x + 4, a.y + 7), ImVec2(b.x + 4, b.y + 7), IM_COL32(0, 0, 0, 120), 16.f * k);
    dl->AddRectFilled(a, b, IM_COL32(252, 250, 242, 255), 16.f * k);
    dl->AddRect(a, b, tierColor(t), 16.f * k, 0, 4.f * k);
  } else {
    dl->AddRectFilled(a, b, IM_COL32(26, 28, 48, 232), 16.f * k);
    dl->AddRect(a, b, tierColor(t), 16.f * k, 0, 2.f * k);
  }
  for (int q = 0; q <= t; ++q) star(dl, ImVec2(a.x + 24.f * k + q * 24.f * k, a.y + 24.f * k), 9.f * k, tierColor(t));
  if (selected) capIcon(dl, ImVec2(b.x - 30.f * k, a.y + 28.f * k));
  const ImVec2 bc(cx, a.y + h * .40f);                               // pastille avec l'initiale
  dl->AddCircleFilled(ImVec2(bc.x + 2, bc.y + 3), 33.f * k, IM_COL32(0, 0, 0, 80), 32);
  dl->AddCircleFilled(bc, 33.f * k, tierColor(t), 32);
  dl->AddCircle(bc, 33.f * k, kWhite, 32, 3.f * k);
  { // première lettre (UTF-8)
    const char* s = kItems[it].label; unsigned char c0 = (unsigned char)s[0];
    int len = c0 >= 0xF0 ? 4 : c0 >= 0xE0 ? 3 : c0 >= 0xC0 ? 2 : 1;
    char ini[8] = {0}; memcpy(ini, s, len);
    textC(dl, 38.f * k, bc.x, bc.y - 19.f * k, kWhite, ini);
  }
  fitC(dl, 25.f * k, 14.f * k, w - 22.f * k, cx, a.y + h * .64f, selected ? kInk : kWhite, kItems[it].label, !selected);
  char pr[24]; int cost = price(it); snprintf(pr, sizeof(pr), "%d", cost);
  const bool can = game::coins() >= cost;
  const float pw = textW(28.f * k, pr) + 34.f * k, px = cx - pw * .5f, py = a.y + h * .84f;
  coinIcon(dl, ImVec2(px + 12.f * k, py), 12.f * k);
  text(dl, 28.f * k, ImVec2(px + 30.f * k, py - 15.f * k), can ? (selected ? IM_COL32(190, 120, 0, 255) : kYellow) : IM_COL32(235, 80, 80, 255), pr, !selected);
}

void shop(u32 pressed) {
  buildLost(); clampSel(nl);
  if (pressed & pad::B) { mode = Mode::None; return; }
  if (pressed & (pad::L | pad::R)) page ^= 1;
  if (page == 0 && nl) {
    if (pressed & pad::Up && sel >= 4) sel -= 4;
    if (pressed & pad::Down) { if (sel + 4 < nl) sel += 4; else if (sel / 4 < (nl - 1) / 4) sel = nl - 1; }
    if (pressed & pad::Left && sel % 4) --sel;
    if (pressed & pad::Right && sel % 4 < 3 && sel + 1 < nl) ++sel;
    int row = sel / 4; if (row < rowOff) rowOff = row; if (row > rowOff + 1) rowOff = row - 1;
    if (pressed & pad::A) { buy(lostList[sel]); buildLost(); clampSel(nl); }
  }
  ImGuiIO& io = ImGui::GetIO();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  const float k = K(), W = io.DisplaySize.x, H = io.DisplaySize.y;
  dim(190);
  title(dl, page == 0 ? "Boutique" : "Inventaire", k);

  { // pièces + coupon
    char c[24]; snprintf(c, sizeof(c), "%d", game::coins());
    const float w = textW(32.f * k, c) + 86.f * k, x1 = W * .93f, y0 = 36.f * k;
    pill(dl, ImVec2(x1 - w, y0), ImVec2(x1, y0 + 54.f * k), IM_COL32(252, 250, 242, 255));
    coinIcon(dl, ImVec2(x1 - w + 32.f * k, y0 + 27.f * k), 17.f * k);
    text(dl, 32.f * k, ImVec2(x1 - w + 62.f * k, y0 + 10.f * k), kInk, c, false);
    if (save().coupon) {
      const char* cp = "Coupon -50 %";
      const float cw = textW(24.f * k, cp) + 40.f * k;
      pill(dl, ImVec2(x1 - w - cw - 16.f * k, y0 + 4.f * k), ImVec2(x1 - w - 16.f * k, y0 + 50.f * k), kYellow);
      text(dl, 24.f * k, ImVec2(x1 - w - cw - 16.f * k + 20.f * k, y0 + 15.f * k), kInk, cp, false);
    }
  }
  { // onglets
    const char* names[2] = {"Boutique", "Inventaire"};
    float x = W * .07f;
    for (int i = 0; i < 2; ++i) {
      const float w = textW(26.f * k, names[i]) + 50.f * k;
      pill(dl, ImVec2(x, 112.f * k), ImVec2(x + w, 156.f * k), i == page ? IM_COL32(252, 250, 242, 255) : IM_COL32(30, 32, 56, 230));
      text(dl, 26.f * k, ImVec2(x + 25.f * k, 122.f * k), i == page ? kInk : IM_COL32(210, 214, 235, 255), names[i], i != page);
      x += w + 14.f * k;
    }
  }

  if (page == 0) {
    if (!nl) textC(dl, 38.f * k, W * .5f, H * .45f, kWhite, "Rien à racheter : aucun malus actif");
    const float gap = 16.f * k, x0 = W * .07f, cw = (W * .86f - 3 * gap) / 4.f, ch = H * .28f, y0 = 188.f * k;
    for (int q = 0; q < nl; ++q) {
      int row = q / 4, col = q % 4;
      if (row < rowOff || row > rowOff + 1) continue;
      ImVec2 a(x0 + col * (cw + gap), y0 + (row - rowOff) * (ch + gap)), b(a.x + cw, a.y + ch);
      if (q == sel) { a.x -= 5.f * k; a.y -= 5.f * k; b.x += 5.f * k; b.y += 5.f * k; }   // la carte choisie grandit
      shopCard(dl, a, b, lostList[q], q == sel, k);
    }
    if (rowOff > 0) dl->AddTriangleFilled(ImVec2(W * .5f - 14, y0 - 14), ImVec2(W * .5f + 14, y0 - 14), ImVec2(W * .5f, y0 - 30), IM_COL32(255, 255, 255, 220));
    if (nl > (rowOff + 2) * 4) { float yb = y0 + 2 * ch + gap + 10.f * k; dl->AddTriangleFilled(ImVec2(W * .5f - 14, yb), ImVec2(W * .5f + 14, yb), ImVec2(W * .5f, yb + 16), IM_COL32(255, 255, 255, 220)); }
    static const char* const L[] = {"A", "B", "L"};
    static const char* const T[] = {"Acheter", "Fermer", "Page"};
    static const char* const L2[] = {"B", "L"};
    static const char* const T2[] = {"Fermer", "Page"};
    if (nl) footer(L, T, 3); else footer(L2, T2, 2);   // rien à acheter : pas de « Acheter »
  } else {
    const Save& s = save();
    const float pw = W * .41f, ph = H * .56f, y0 = 188.f * k;
    for (int col = 0; col < 2; ++col) {
      ImVec2 a(W * .07f + col * (pw + W * .04f), y0), b(a.x + pw, y0 + ph);
      dl->AddRectFilled(ImVec2(a.x + 3, a.y + 6), ImVec2(b.x + 3, b.y + 6), IM_COL32(0, 0, 0, 100), 18.f * k);
      dl->AddRectFilled(a, b, col == 0 ? IM_COL32(60, 190, 90, 255) : IM_COL32(225, 60, 60, 255), 18.f * k);   // bandeau d'en-tête
      dl->AddRectFilled(ImVec2(a.x, a.y + 54.f * k), b, IM_COL32(252, 250, 242, 250), 18.f * k);
      char hd[48]; if (col == 0) snprintf(hd, sizeof(hd), "Bonus"); else snprintf(hd, sizeof(hd), "Malus actifs (%d)", nl);
      text(dl, 30.f * k, ImVec2(a.x + 24.f * k, a.y + 10.f * k), kWhite, hd);
      float y = a.y + 70.f * k; char ln[64];
      auto row = [&](const char* t) { text(dl, 25.f * k, ImVec2(a.x + 26.f * k, y), kInk, t, false); y += 36.f * k; };
      if (col == 0) {
        snprintf(ln, sizeof(ln), "Cœurs en plus : +%d", s.heart); row(ln);
        snprintf(ln, sizeof(ln), "Turbo : %d / 3", s.turbo); row(ln);
        snprintf(ln, sizeof(ln), "Ressorts : %d / 3", s.springs); row(ln);
        snprintf(ln, sizeof(ln), "Double gain : %s", s.doubleCoins ? "oui" : "non"); row(ln);
        snprintf(ln, sizeof(ln), "Bouclier en réserve : %d", s.shield); row(ln);
        snprintf(ln, sizeof(ln), "Coupon en réserve : %d", s.coupon); row(ln);
        if (s.starTime > 0) { snprintf(ln, sizeof(ln), "Étoile active : %d s", (int)s.starTime + 1); row(ln); }
      } else {
        if (!nl) row("Aucun malus actif");
        for (int q = 0; q < nl && q < 11; ++q) {
          dl->AddCircleFilled(ImVec2(a.x + 34.f * k, y + 14.f * k), 8.f * k, tierColor(kItems[lostList[q]].tier), 16);
          text(dl, 25.f * k, ImVec2(a.x + 56.f * k, y), kInk, kItems[lostList[q]].label, false); y += 33.f * k;
        }
        if (nl > 11) { snprintf(ln, sizeof(ln), "… +%d", nl - 11); row(ln); }
      }
    }
    static const char* const L[] = {"B", "L"};
    static const char* const T[] = {"Fermer", "Page"};
    footer(L, T, 2);
  }
}

// ------------------------------------------------------------------ menu debug
void debugMenu(u32 pressed) {
  buildLost();
  const int total = nl + 1;   // dernière ligne : Tout rendre
  clampSel(total);
  if (pressed & pad::Up && sel > 0) --sel;
  if (pressed & pad::Down && sel < total - 1) ++sel;
  if (pressed & pad::B) { mode = Mode::None; return; }
  if (pressed & pad::A) {
    if (sel == nl) restoreAll(); else restoreFree(lostList[sel]);
    buildLost(); clampSel(nl + 1);
  }
  const int visible = 7;
  if (sel < dbgOff) dbgOff = sel;
  if (sel > dbgOff + visible - 1) dbgOff = sel - visible + 1;
  if (dbgOff > nl + 1 - visible) dbgOff = nl + 1 - visible;
  if (dbgOff < 0) dbgOff = 0;

  dim(150);
  ImGuiIO& io = ImGui::GetIO();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  const float k = K(), W = io.DisplaySize.x, H = io.DisplaySize.y;
  const float rowW = 560.f * k, rowH = 56.f * k;
  const int shown = (nl + 1 < visible) ? nl + 1 : visible;
  const float top = (H - 58.f - shown * rowH) * .5f + 30.f * k, x0 = (W - rowW) * .5f;

  const char* ttl = "Menu debug";
  text(dl, 44.f * k, ImVec2((W - textW(44.f * k, ttl)) * .5f, top - 108.f * k), kWhite, ttl);
  const char* sub = nl ? "Rendre un malus gratuitement" : "Aucun malus actif";
  text(dl, 24.f * k, ImVec2((W - textW(24.f * k, sub)) * .5f, top - 52.f * k), IM_COL32(255, 235, 140, 255), sub);

  for (int r = 0; r < shown; ++r) {
    int idx = dbgOff + r;
    bool last = idx == nl;
    const char* label = last ? "Tout rendre" : kItems[lostList[idx]].label;
    ImVec2 a(x0, top + r * rowH), b(x0 + rowW, a.y + rowH - 8.f * k);
    float midY = (a.y + b.y) * .5f;
    if (idx == sel) {
      dl->AddRectFilled(ImVec2(a.x + 3, a.y + 4), ImVec2(b.x + 3, b.y + 4), IM_COL32(0, 0, 0, 90), 18.f * k);   // ombre
      dl->AddRectFilled(a, b, IM_COL32(255, 255, 255, 248), 18.f * k);
      capIcon(dl, ImVec2(a.x + 36.f * k, midY + 4));
      text(dl, 30.f * k, ImVec2(a.x + 72.f * k, midY - 16.f * k), kInk, label, false);
    } else {
      text(dl, 28.f * k, ImVec2(a.x + 72.f * k, midY - 15.f * k), IM_COL32(255, 255, 255, 235), label);
    }
    if (!last) dl->AddCircleFilled(ImVec2(b.x - 30.f * k, midY), 8.f * k, tierColor(kItems[lostList[idx]].tier), 16);   // palier du malus
  }
  if (dbgOff > 0)
    dl->AddTriangleFilled(ImVec2(W * .5f - 12, top - 8), ImVec2(W * .5f + 12, top - 8), ImVec2(W * .5f, top - 22), IM_COL32(255, 255, 255, 220));
  if (dbgOff + visible < nl + 1)
    dl->AddTriangleFilled(ImVec2(W * .5f - 12, top + shown * rowH + 2), ImVec2(W * .5f + 12, top + shown * rowH + 2), ImVec2(W * .5f, top + shown * rowH + 16), IM_COL32(255, 255, 255, 220));

  static const char* const L[] = {"A", "B"};
  static const char* const T[] = {"Rendre", "Fermer"};
  footer(L, T, 2);
}

// Entrée « Menu debug » sous la dernière ligne du menu pause, au même style que les lignes du jeu
void pauseEntry(int count) {
  ImGuiIO& io = ImGui::GetIO();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  const float W = io.DisplaySize.x, H = io.DisplaySize.y, k = H / 720.f;
  const float cy = H * (0.47f + 0.08f * (count - 1));   // une ligne sous la dernière du jeu
  const char* label = "Menu debug";
  if (onEntry) {
    ImVec2 a(W * 0.17f, cy - 32.f * k), b(W * 0.47f, cy + 32.f * k);
    dl->AddRectFilled(ImVec2(a.x + 3, a.y + 4), ImVec2(b.x + 3, b.y + 4), IM_COL32(0, 0, 0, 90), 6.f);
    dl->AddRectFilled(a, b, IM_COL32(250, 250, 250, 255), 6.f);
    capIcon(dl, ImVec2(a.x + 24.f * k, cy + 4.f * k));
    dl->AddText(ImGui::GetFont(), 34.f * k, ImVec2(W * 0.20f, cy - 18.f * k), kInk, label);
  } else {
    text(dl, 28.f * k, ImVec2(W * 0.20f, cy - 15.f * k), IM_COL32(255, 255, 255, 240), label);
  }
}

// Bulle de retour (nage verrouillée) : Mario est ramené au dernier point sûr
void rescueBubble() {
  if (game::rescueT <= 0.f) return;
  ImGuiIO& io = ImGui::GetIO();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  const float k = K(), W = io.DisplaySize.x, H = io.DisplaySize.y;
  const float a = game::rescueT > 0.8f ? 1.f : game::rescueT / 0.8f;     // fondu de sortie
  const int A = (int)(255 * a);
  const ImVec2 c(W * .5f, H * .42f);
  const float r = (92.f + 5.f * sinf(game::rescueT * 6.f)) * k;
  dl->AddCircleFilled(c, r, IM_COL32(120, 200, 255, (int)(70 * a)), 48);
  dl->AddCircleFilled(c, r * .8f, IM_COL32(170, 225, 255, (int)(40 * a)), 48);
  dl->AddCircle(c, r, IM_COL32(230, 245, 255, (int)(200 * a)), 48, 4.f * k);
  dl->PathArcTo(ImVec2(c.x, c.y), r * .78f, PI * 1.12f, PI * 1.45f, 12);
  dl->PathStroke(IM_COL32(255, 255, 255, (int)(210 * a)), 0, 7.f * k);
  dl->AddCircleFilled(ImVec2(c.x + r * .45f, c.y + r * .35f), 6.f * k, IM_COL32(255, 255, 255, (int)(160 * a)), 12);
  const char* t1 = "Nage verrouillée";
  const char* t2 = "Retour au dernier point";
  text(dl, 38.f * k, ImVec2(c.x - textW(38.f * k, t1) * .5f, c.y + r + 18.f * k), IM_COL32(255, 255, 255, A), t1);
  text(dl, 26.f * k, ImVec2(c.x - textW(26.f * k, t2) * .5f, c.y + r + 64.f * k), IM_COL32(255, 235, 140, A), t2);
}

void banner() {
  if (!lostCount()) return;
  ImGuiIO& io = ImGui::GetIO();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  const float k = K(), W = io.DisplaySize.x;
  int list[64], n = 0;
  for (int t = 0; t < TierCount; ++t) for (int i = 0; i < ItemCount; ++i) if (isLost(i) && kItems[i].tier == t) list[n++] = i;
  const int shown = n < 8 ? n : 8;
  const float w = 250.f * k, x1 = W - 18.f * k, y0 = 16.f * k, h = (46.f + shown * 28.f + (n > shown ? 26.f : 0.f)) * k;
  dl->AddRectFilled(ImVec2(x1 - w, y0), ImVec2(x1, y0 + h), IM_COL32(12, 14, 30, 170), 14.f * k);
  dl->AddRectFilled(ImVec2(x1 - w, y0), ImVec2(x1, y0 + 44.f * k), IM_COL32(225, 60, 60, 235), 14.f * k);
  dl->AddRectFilled(ImVec2(x1 - w, y0 + 30.f * k), ImVec2(x1, y0 + 46.f * k), IM_COL32(12, 14, 30, 200), 0.f);
  char hd[32]; snprintf(hd, sizeof(hd), "Malus actifs (%d)", n);
  text(dl, 22.f * k, ImVec2(x1 - w + 14.f * k, y0 + 8.f * k), kWhite, hd, false);
  for (int q = 0; q < shown; ++q) {
    float y = y0 + 46.f * k + q * 28.f * k;
    dl->AddCircleFilled(ImVec2(x1 - w + 22.f * k, y + 11.f * k), 6.f * k, tierColor(kItems[list[q]].tier), 12);
    char b[40]; shortLabel(b, sizeof(b), kItems[list[q]].label, 20);
    text(dl, 20.f * k, ImVec2(x1 - w + 38.f * k, y), kWhite, b);
  }
  if (n > shown) { char m[16]; snprintf(m, sizeof(m), "… +%d", n - shown); text(dl, 20.f * k, ImVec2(x1 - w + 38.f * k, y0 + 46.f * k + shown * 28.f * k), IM_COL32(255, 200, 200, 255), m); }
}
}  // namespace

void draw() {
  float dt = ImGui::GetIO().DeltaTime;
  tickTimers(dt);
  const pad::Snap& s = pad::snap();
  const bool inScene = game::inScene();
  const bool paused = game::paused();
  u32 eff = s.held | (s.ly > .5f ? pad::Up : 0) | (s.ly < -.5f ? pad::Down : 0) | (s.lx < -.5f ? pad::Left : 0) | (s.lx > .5f ? pad::Right : 0);
  u32 pressed = eff & ~prevEff; prevEff = eff;
  bool dpadUp = (s.held & pad::Up) != 0;                       // la croix seulement (pas le stick, sinon avancer ouvrirait la boutique)
  bool dpadUpPressed = dpadUp && !prevDpadUp; prevDpadUp = dpadUp;
  const Mode modeAtStart = mode;

  if (!inScene) mode = Mode::None;                             // plus de scène (titre, chargement…) : on ferme tout
  if (mode == Mode::Debug && !paused) mode = Mode::None;       // le menu debug n'existe que dans le menu pause

  if (!anim && mode == Mode::None && !paused) {
    Batch b;
    if (takeBatch(b)) startBatch(b);   // quand Mario reprend le contrôle
  }
  // menu debug : entrée sous la liste du menu pause (Bas depuis la dernière ligne, A pour ouvrir) ; Y reste un raccourci
  const game::PauseList pl = game::pauseList();
  const bool listUp = cfg().debug && mode == Mode::None && pl.main;
  if (!listUp) onEntry = false;
  else if (!onEntry) { if (pl.cur == pl.count - 1 && (pressed & pad::Down)) onEntry = true; }
  else if (pressed & (pad::Up | pad::B)) onEntry = false;
  else if (pressed & pad::A) { onEntry = false; mode = Mode::Debug; sel = 0; dbgOff = 0; }
  if (mode == Mode::None && cfg().debug && paused && (pressed & pad::Y)) { mode = Mode::Debug; sel = 0; dbgOff = 0; }
  // boutique : croix haut, Mario libre de ses mouvements
  if (mode == Mode::None && !anim && dpadUpPressed && inScene && !paused && game::hasControl() && game::onGround()) {
    mode = Mode::Shop; page = 0; sel = 0; rowOff = 0;
  }

  if (anim) drawAnim(dt);
  if (mode == Mode::Shop) shop(pressed);
  else if (mode == Mode::Debug) debugMenu(pressed);
  else {
    if (listUp) pauseEntry(pl.count);
    if (!anim && !paused) { banner(); rescueBubble(); }
  }

  // masquage des touches : tant qu'un menu est ouvert, puis jusqu'au relâchement des touches (évite que le jeu reçoive le B de fermeture)
  if (modeAtStart != Mode::None && mode == Mode::None) releaseWait = true;
  const u32 keys = pad::A | pad::B | pad::X | pad::Y | pad::Up | pad::Down | pad::Left | pad::Right;
  bool neutral = !(s.held & keys) && fabsf(s.lx) < .3f && fabsf(s.ly) < .3f;
  if (releaseWait && neutral) releaseWait = false;
  pad::captureInput = mode != Mode::None || releaseWait || onEntry;   // ni Mario ni la caméra ne reçoivent de commande
}
}  // namespace sd::ui
