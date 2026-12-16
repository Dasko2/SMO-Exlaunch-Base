#pragma once
// Point d'entrée du mod, branché dans src/program/main.cpp de la base.
namespace sd {
void install();      // hooks + manettes (à appeler dans exl_main, après runCodePatches)
void drawFrame();    // à enregistrer avec nvnImGui::addDrawFunc
}  // namespace sd
