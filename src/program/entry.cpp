#include "entry.hpp"
#include "lib.hpp"
#include "nn/fs.h"
#include "core.hpp"
#include "pad.hpp"
#include "ui.hpp"

// 1 = le mod lit/masque la manette avec ses propres hooks nn::hid (pad.cpp).
// Mettre 0 si la base (helpers/InputHelper) hooke déjà GetNpadStates : deux hooks sur la même fonction se gênent.
#define SD_OWN_PAD_HOOKS 1

namespace sd::hooks { void installAll(); }

namespace sd {
void install() {
#if SD_OWN_PAD_HOOKS
  pad::install();
#endif
  hooks::installAll();
}

void drawFrame() {
  // Config + sauvegarde lues à la 1re image, quand la carte SD est sûrement prête (pas dans exl_main).
  static bool ready = false;
  if (!ready) {
    ready = true;
    nn::fs::MountSdCardForDebug("sd");   // résultat ignoré si déjà monté
    nn::fs::CreateDirectory("sd:/smo_double");
    core::init();
  }
  ui::draw();
}
}  // namespace sd
