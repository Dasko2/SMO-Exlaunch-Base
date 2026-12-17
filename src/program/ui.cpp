#include "ui.hpp"
#include <cfloat>
#include <cmath>
#include <cstdio>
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
bool releaseWait = false;   // après fermeture d'un menu : on garde les touches masquées jusqu'à leur relâchement

// ------------------------------------------------------------------ roues
struct Slice { const char* label; int weight; ImU32 col; };
struct Wheel {
  Slice sl[64]; int n = 0; int target = 0;
  float rotEnd = 0, start = 0, dur = 1; int lastIdx = -1; bool shown = false;
};
struct Col { DrawResult r; Wheel bonus, tier, item; float end = 0; };
Col cols[3]; int ncols = 0; float animT = 0; bool anim = false;

float totalW(const Wheel& w) { int t = 0; for (int i = 0; i < w.n; ++i) t += w.sl[i].weight; return (float)t; }
void arm(Wheel& w, int target, float start, float dur, u32 seed) {
  w.target = target; w.start = start; w.dur = dur; w.lastIdx = -1; w.shown = true;
  float tot = totalW(w), a = 0;
  for (int i = 0; i < target; ++i) a += w.sl[i].weight;
  float wid = w.sl[target].weight / tot * 2 * PI;
  float jit = (((seed * 2654435761u) >> 8 & 0xff) / 255.f - 0.5f) * 0.7f * wid;
  float theta = a / tot * 2 * PI + wid * 0.5f + jit;
  float base = fmodf(-PI / 2 - theta, 2 * PI); if (base < 0) base += 2 * PI;
  w.rotEnd = base + 6 * PI;
}
float rotAt(const Wheel& w, float t) {
  float u = (t - w.start) / w.dur; u = u < 0 ? 0 : (u > 1 ? 1 : u);
  float inv = 1 - u; return w.rotEnd * (1 - inv * inv * inv);   // ralentissement progressif
}
int indexUnder(const Wheel& w, float rot) {
  float a = fmodf(-PI / 2 - rot, 2 * PI); if (a < 0) a += 2 * PI;
  float tot = totalW(w), acc = 0;
  for (int i = 0; i < w.n; ++i) { acc += w.sl[i].weight / tot * 2 * PI; if (a < acc) return i; }
  return w.n - 1;
}
void drawWheel(Wheel& w, float t, float R, ImU32 frame, bool& tick) {
  ImVec2 p = ImGui::GetCursorScreenPos();
  ImGui::Dummy(ImVec2(2 * R + 8, 2 * R + 14));
  ImVec2 c(p.x + R + 4, p.y + R + 10);
  ImDrawList* dl = ImGui::GetWindowDrawList();
  if (!w.shown) { dl->AddCircle(c, R, IM_COL32(120, 120, 120, 160), 48, 2.f); return; }
  float rot = rotAt(w, t), tot = totalW(w), acc = 0;
  for (int i = 0; i < w.n; ++i) {
    float a0 = rot + acc / tot * 2 * PI; acc += (float)w.sl[i].weight;
    float a1 = rot + acc / tot * 2 * PI;
    dl->PathLineTo(c); dl->PathArcTo(c, R, a0, a1, 24); dl->PathFillConvex(w.sl[i].col);
    if (w.n <= 6) {
      float am = (a0 + a1) * 0.5f;
      dl->AddText(ImVec2(c.x + cosf(am) * R * 0.55f - 24, c.y + sinf(am) * R * 0.55f - 6), IM_COL32_WHITE, w.sl[i].label);
    }
  }
  dl->AddCircle(c, R, frame, 48, 3.f);
  dl->AddTriangleFilled(ImVec2(c.x - 7, c.y - R - 9), ImVec2(c.x + 7, c.y - R - 9), ImVec2(c.x, c.y - R + 5), IM_COL32_WHITE);
  int idx = indexUnder(w, rot);
  if (t < w.start + w.dur && idx != w.lastIdx) { if (w.lastIdx >= 0) tick = true; w.lastIdx = idx; }  // tic à chaque part
}
bool done(const Wheel& w, float t) { return t >= w.start + w.dur; }

void startBatch(const Batch& b) {
  ncols = b.n; animT = 0; anim = true; setAnimActive(true);
  static const ImU32 greens[] = {IM_COL32(40,140,60,255), IM_COL32(60,170,80,255)};
  static const ImU32 tierCol[] = {IM_COL32(60,160,70,255), IM_COL32(220,140,30,255), IM_COL32(200,50,50,255)};
  for (int i = 0; i < ncols; ++i) {
    Col& c = cols[i]; c.r = b.r[i];
    float stag = 0.4f * i;                      // arrêt de gauche à droite, 0,4 s d'écart
    c.bonus = Wheel(); c.tier = Wheel(); c.item = Wheel();
    c.bonus.n = BonusCount;
    for (int k = 0; k < BonusCount; ++k) c.bonus.sl[k] = {kBonus[k].label, kBonus[k].weight, greens[k & 1]};
    arm(c.bonus, c.r.bonus, 0, 2.0f + stag, c.r.bonus * 31 + i);
    if (c.r.spared) {
      c.tier.sl[0] = {"Épargné", 1, IM_COL32(90,90,110,255)}; c.tier.n = 1;
      arm(c.tier, 0, 0, 1.5f + stag, i);
      c.end = 1.5f + stag + 1.0f;
    } else {
      int ti = 0;
      for (int t = 0; t < TierCount; ++t) if (c.r.tierMask >> t & 1) {
        if (t == c.r.tier) ti = c.tier.n;
        c.tier.sl[c.tier.n++] = {kTierName[t], kTierWeight[t], tierCol[t]};
      }
      arm(c.tier, ti, 0, 1.5f + stag, c.r.item + i);
      int ii = 0;
      for (int k = 0; k < c.r.poolN; ++k) {
        if (c.r.pool[k] == c.r.item) ii = k;
        c.item.sl[c.item.n++] = {kItems[c.r.pool[k]].label, 1, tierCol[kItems[c.r.pool[k]].tier]};
      }
      arm(c.item, ii, 1.5f + stag, 2.0f, c.r.item * 7 + i);
      c.item.shown = false;                     // la roue d'éléments apparaît après celle des paliers
      c.end = 1.5f + stag + 2.0f + 1.0f;
    }
  }
}
void drawAnim(float dt) {
  animT += dt;
  ImGuiIO& io = ImGui::GetIO();
  ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * .5f, io.DisplaySize.y * .5f), 0, ImVec2(.5f, .5f));
  ImGui::SetNextWindowBgAlpha(0.8f);
  ImGui::Begin("##roues", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings);
  const float R = ncols == 1 ? 80.f : 58.f;
  bool tick = false; float last = 0;
  for (int i = 0; i < ncols; ++i) {
    Col& c = cols[i];
    if (i) ImGui::SameLine(0, 24);
    ImGui::BeginGroup();
    ImGui::Text("Lune %d", i + 1);
    drawWheel(c.bonus, animT, R, IM_COL32(60, 220, 90, 255), tick);
    if (done(c.bonus, animT)) {
      if (c.r.bonus == B_Jackpot || c.r.bonusSecond) ImGui::TextColored(ImVec4(.4f, 1, .5f, 1), "%s +50", kBonus[c.r.bonus].label);
      else ImGui::TextColored(ImVec4(.4f, 1, .5f, 1), "%s", kBonus[c.r.bonus].label);
    } else ImGui::TextUnformatted(" ");
    bool showItem = !c.r.spared && animT >= c.tier.start + c.tier.dur;
    if (showItem) c.item.shown = true;
    drawWheel((c.r.spared || !c.item.shown) ? c.tier : c.item, animT, R, IM_COL32(230, 60, 60, 255), tick);
    if (c.r.spared && done(c.tier, animT)) ImGui::TextColored(ImVec4(.8f, .8f, 1, 1), "Épargné");
    else if (!c.r.spared && done(c.item, animT) && c.item.shown) {
      if (c.r.shielded) ImGui::TextColored(ImVec4(.5f, .8f, 1, 1), "Bouclier : %s annulé", kItems[c.r.item].label);
      else ImGui::TextColored(ImVec4(1, .4f, .4f, 1), "%s", kItems[c.r.item].label);
    } else ImGui::TextUnformatted(" ");
    ImGui::EndGroup();
    if (c.end > last) last = c.end;
  }
  ImGui::End();
  if (tick) game::playTick();
  if (animT >= last) { anim = false; setAnimActive(false); }
}

// ------------------------------------------------------------------ boutique / debug
int lostList[64], nl = 0;
int page = 0, sel = 0, rowOff = 0, dbgOff = 0;
void buildLost() {
  nl = 0;
  for (int t = 0; t < TierCount; ++t)
    for (int i = 0; i < ItemCount; ++i) if (isLost(i) && kItems[i].tier == t) lostList[nl++] = i;
}
void clampSel(int total) { if (sel >= total) sel = total - 1; if (sel < 0) sel = 0; }
ImU32 tierColor(int t) { static const ImU32 c[] = {IM_COL32(70,200,90,255), IM_COL32(240,150,30,255), IM_COL32(230,60,60,255)}; return c[t]; }
void dim() {
  ImGuiIO& io = ImGui::GetIO();
  ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), io.DisplaySize, IM_COL32(0, 0, 0, 150));
}
void panelBegin(const char* id, float w, float h) {
  ImGuiIO& io = ImGui::GetIO();
  ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * .5f, io.DisplaySize.y * .5f), 0, ImVec2(.5f, .5f));
  ImGui::SetNextWindowSize(ImVec2(w, h));
  ImGui::Begin(id, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings);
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
  dim(); panelBegin("##boutique", 920, 520);
  ImGui::Text("%s    Pièces : %d%s", page == 0 ? "[ Boutique ]   Inventaire" : "  Boutique   [ Inventaire ]", game::coins(), save().coupon ? "    Coupon -50 % prêt" : "");
  ImGui::Separator();
  ImDrawList* dl = ImGui::GetWindowDrawList();
  if (page == 0) {
    if (!nl) ImGui::Text("Rien à racheter : aucun malus actif.");
    ImVec2 o = ImGui::GetCursorScreenPos();
    for (int k = 0; k < nl; ++k) {
      int row = k / 4, colI = k % 4;
      if (row < rowOff || row > rowOff + 1) continue;
      int it = lostList[k], t = kItems[it].tier;
      ImVec2 a(o.x + colI * 218, o.y + (row - rowOff) * 190), b(a.x + 206, a.y + 178);
      dl->AddRectFilled(a, b, IM_COL32(30, 30, 40, 235), 8.f);
      dl->AddRect(a, b, tierColor(t), 8.f, 0, k == sel ? 5.f : 2.f);   // liseré = palier
      char s[16] = {0}; for (int q = 0; q <= t; ++q) s[q] = '*';          // 1 à 3 étoiles
      dl->AddText(ImVec2(a.x + 10, a.y + 10), tierColor(t), s);
      dl->AddText(ImVec2(a.x + 10, a.y + 60), IM_COL32_WHITE, kItems[it].label);
      char pr[32]; snprintf(pr, sizeof(pr), "%d pièces", price(it));
      dl->AddText(ImVec2(a.x + 10, a.y + 140), IM_COL32(255, 220, 90, 255), pr);
    }
    ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + 385));
    ImGui::TextUnformatted("Stick/Croix : choisir   A : acheter   B : fermer   L/R : page");
  } else {
    const Save& s = save();
    ImGui::Text("Bonus : Cœurs +%d  Turbo %d/3  Ressorts %d/3  Double gain %s", s.heart, s.turbo, s.springs, s.doubleCoins ? "oui" : "non");
    ImGui::Text("En réserve : Bouclier %d  Coupon %d%s", s.shield, s.coupon, s.starTime > 0 ? "   Étoile active" : "");
    ImGui::Separator(); ImGui::Text("Malus actifs (%d) :", nl);
    for (int k = 0; k < nl; ++k) ImGui::TextColored(ImVec4(1, .5f, .5f, 1), "  %s", kItems[lostList[k]].label);
  }
  ImGui::End();
}

// ------------------------------------------------------------------ style « menus Odyssey »
constexpr ImU32 kInk = IM_COL32(45, 42, 52, 255), kRed = IM_COL32(225, 35, 45, 255), kYellow = IM_COL32(255, 205, 20, 255);
float textW(float sz, const char* t) { return ImGui::GetFont()->CalcTextSizeA(sz, FLT_MAX, 0.f, t).x; }
void text(ImDrawList* dl, float sz, ImVec2 p, ImU32 col, const char* t, bool shadow = true) {
  if (shadow) dl->AddText(ImGui::GetFont(), sz, ImVec2(p.x + 2, p.y + 2), IM_COL32(0, 0, 0, 150), t);
  dl->AddText(ImGui::GetFont(), sz, p, col, t);
}
void capIcon(ImDrawList* dl, ImVec2 c) {                       // petite casquette rouge devant l'élément choisi
  dl->PathArcTo(c, 13.f, PI, 2 * PI, 16); dl->PathFillConvex(kRed);
  dl->AddRectFilled(ImVec2(c.x - 15, c.y - 1), ImVec2(c.x + 18, c.y + 5), kRed, 3.f);
}
void keyGlyph(ImDrawList* dl, ImVec2 c, const char* letter) {  // pastille de bouton (A, B, Y…)
  dl->AddCircleFilled(c, 14.f, kInk, 24);
  ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(20.f, FLT_MAX, 0.f, letter);
  dl->AddText(ImGui::GetFont(), 20.f, ImVec2(c.x - ts.x * .5f, c.y - ts.y * .5f), IM_COL32_WHITE, letter);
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

  dim();
  ImGuiIO& io = ImGui::GetIO();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  const float W = io.DisplaySize.x, H = io.DisplaySize.y;
  const float rowW = 560.f, rowH = 56.f;
  const int shown = (nl + 1 < visible) ? nl + 1 : visible;
  const float top = (H - 58.f - shown * rowH) * .5f + 30.f, x0 = (W - rowW) * .5f;

  const char* title = "Menu debug";
  text(dl, 44.f, ImVec2((W - textW(44.f, title)) * .5f, top - 108.f), IM_COL32_WHITE, title);
  const char* sub = nl ? "Rendre un malus gratuitement" : "Aucun malus actif";
  text(dl, 24.f, ImVec2((W - textW(24.f, sub)) * .5f, top - 52.f), IM_COL32(255, 235, 140, 255), sub);

  for (int r = 0; r < shown; ++r) {
    int idx = dbgOff + r;
    bool last = idx == nl;
    const char* label = last ? "Tout rendre" : kItems[lostList[idx]].label;
    ImVec2 a(x0, top + r * rowH), b(x0 + rowW, a.y + rowH - 8.f);
    float midY = (a.y + b.y) * .5f;
    if (idx == sel) {
      dl->AddRectFilled(ImVec2(a.x + 3, a.y + 4), ImVec2(b.x + 3, b.y + 4), IM_COL32(0, 0, 0, 90), 18.f);   // ombre
      dl->AddRectFilled(a, b, IM_COL32(255, 255, 255, 248), 18.f);
      capIcon(dl, ImVec2(a.x + 36, midY + 4));
      text(dl, 30.f, ImVec2(a.x + 72, midY - 16), kInk, label, false);
    } else {
      text(dl, 28.f, ImVec2(a.x + 72, midY - 15), IM_COL32(255, 255, 255, 235), label);
    }
    if (!last) dl->AddCircleFilled(ImVec2(b.x - 30, midY), 8.f, tierColor(kItems[lostList[idx]].tier), 16);   // palier du malus
  }
  if (dbgOff > 0)
    dl->AddTriangleFilled(ImVec2(W * .5f - 12, top - 8), ImVec2(W * .5f + 12, top - 8), ImVec2(W * .5f, top - 22), IM_COL32(255, 255, 255, 220));
  if (dbgOff + visible < nl + 1)
    dl->AddTriangleFilled(ImVec2(W * .5f - 12, top + shown * rowH + 2), ImVec2(W * .5f + 12, top + shown * rowH + 2), ImVec2(W * .5f, top + shown * rowH + 16), IM_COL32(255, 255, 255, 220));

  static const char* const L[] = {"A", "B"};
  static const char* const T[] = {"Rendre", "Fermer"};
  footer(L, T, 2);
}
// Entrée « Menu debug » ajoutée sous la dernière ligne du menu pause (même style que les lignes du jeu)
bool onEntry = false;   // le curseur est sur notre entrée (le curseur du jeu reste sur la dernière ligne)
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
void banner() {
  if (!lostCount()) return;
  ImGuiIO& io = ImGui::GetIO();
  ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 12, 12), 0, ImVec2(1, 0));
  ImGui::SetNextWindowBgAlpha(0.55f);
  ImGui::Begin("##bandeau", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings);
  ImGui::TextColored(ImVec4(1, .45f, .45f, 1), "Malus actifs (%d)", lostCount());
  int shown = 0;
  for (int t = 0; t < TierCount; ++t) for (int i = 0; i < ItemCount; ++i)
    if (isLost(i) && kItems[i].tier == t) { if (shown++ < 8) ImGui::Text("%s", kItems[i].label); }
  if (shown > 8) ImGui::Text("… +%d", shown - 8);
  ImGui::End();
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
    if (!anim && !paused) banner();
  }

  // masquage des touches : tant qu'un menu est ouvert, puis jusqu'au relâchement des touches (évite que le jeu reçoive le B de fermeture)
  if (modeAtStart != Mode::None && mode == Mode::None) releaseWait = true;
  const u32 keys = pad::A | pad::B | pad::X | pad::Y | pad::Up | pad::Down | pad::Left | pad::Right;
  bool neutral = !(s.held & keys) && fabsf(s.lx) < .3f && fabsf(s.ly) < .3f;
  if (releaseWait && neutral) releaseWait = false;
  pad::captureInput = mode != Mode::None || releaseWait || onEntry;       // ni Mario ni la caméra ne reçoivent de commande
}
}  // namespace sd::ui
