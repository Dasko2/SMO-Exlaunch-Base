#pragma once
#include "data.hpp"
namespace sd::pad {
enum : u32 { A = 1u << 0, B = 1u << 1, X = 1u << 2, Y = 1u << 3, L = 1u << 6, R = 1u << 7, ZL = 1u << 8,
             ZR = 1u << 9, Left = 1u << 12, Up = 1u << 13, Right = 1u << 14, Down = 1u << 15 };
struct Snap { u32 held = 0; float lx = 0, ly = 0; };
extern bool captureInput;      // vrai : le jeu reçoit des boutons et sticks à zéro
const Snap& snap();            // état brut de la manette (avant masquage)
void install();
}  // namespace sd::pad
