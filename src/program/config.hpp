#pragma once
// Lecture de sd:/smo_double/config.txt (une ligne = un réglage, ligne fausse ignorée).
#include <cstdlib>
#include <cstring>
#include "data.hpp"
#include "io.hpp"
namespace sd {
struct Config {
  int tierPrice[TierCount] = {kTierDefaultPrice[0], kTierDefaultPrice[1], kTierDefaultPrice[2]};
  int itemPrice[ItemCount];   // -1 = utiliser le palier
  int maxHigh = 3;            // malus élevés actifs max
  int maxTotal = 8;           // malus actifs max
  bool debug = true;          // menu debug

  Config() { for (int i = 0; i < ItemCount; ++i) itemPrice[i] = -1; }
  int price(int item) const { return itemPrice[item] >= 0 ? itemPrice[item] : tierPrice[kItems[item].tier]; }

  void load(const char* path) {
    static char buf[4096];
    size_t n = 0;
    if (!io::readFile(path, buf, sizeof(buf) - 1, &n)) return;
    buf[n] = 0;
    char* line = buf;
    while (*line) {
      char* e = line;
      while (*e && *e != '\n') ++e;
      char sv = *e; *e = 0;
      parseLine(line);
      if (!sv) break;
      line = e + 1;
    }
  }

 private:
  static char* trim(char* s) {
    while (*s == ' ' || *s == '\t' || *s == '\r') ++s;
    char* e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r')) *--e = 0;
    return s;
  }
  void parseLine(char* raw) {
    char* l = trim(raw);
    if (!*l || *l == '#') return;
    char* eq = strchr(l, '=');
    if (!eq) return;
    *eq = 0;
    char* key = trim(l); char* val = trim(eq + 1);
    for (char* p = key; *p; ++p) if (*p >= 'A' && *p <= 'Z') *p += 32;
    char* end = nullptr;
    long v = strtol(val, &end, 10);
    if (end == val || *end || v < 0 || v > 99999) return;  // ligne fausse : ignorée
    if (!strcmp(key, "prix.faible")) tierPrice[T_Faible] = (int)v;
    else if (!strcmp(key, "prix.moyen")) tierPrice[T_Moyen] = (int)v;
    else if (!strcmp(key, "prix.eleve")) tierPrice[T_Eleve] = (int)v;
    else if (!strcmp(key, "malus.max_eleves")) maxHigh = (int)v;
    else if (!strcmp(key, "malus.max_total")) maxTotal = (int)v;
    else if (!strcmp(key, "debug")) debug = v != 0;
    else if (!strncmp(key, "prix.mouvement.", 15)) setItem(K_Move, key + 15, (int)v);
    else if (!strncmp(key, "prix.capture.", 13)) setItem(K_Capture, key + 13, (int)v);
  }
  void setItem(Kind k, const char* slug, int v) {
    for (int i = 0; i < ItemCount; ++i)
      if (kItems[i].kind == k && !strcmp(kItems[i].slug, slug)) { itemPrice[i] = v; return; }
  }
};
}  // namespace sd
