#include "pad.hpp"
#include <cstring>
#include "lib.hpp"
#include "nn/hid.h"

namespace sd::pad {
bool captureInput = false;
static Snap s;
const Snap& snap() { return s; }

template <typename T> static void process(T* st, int n) {
  if (n <= 0) return;
  u64 m = 0; memcpy(&m, &st[0].mButtons, sizeof(m));   // bits NpadButton : A=0 … Down=15
  s.held = (u32)m;
  s.lx = st[0].mAnalogStickL.X / 32767.f; s.ly = st[0].mAnalogStickL.Y / 32767.f;
  if (captureInput)
    for (int i = 0; i < n; ++i) { memset(&st[i].mButtons, 0, sizeof(st[i].mButtons)); st[i].mAnalogStickL.X = st[i].mAnalogStickL.Y = 0; st[i].mAnalogStickR.X = st[i].mAnalogStickR.Y = 0; }
}
HOOK_DEFINE_TRAMPOLINE(FullKeyHook) { static void Callback(nn::hid::NpadFullKeyState* o, int n, const u32& id) { Orig(o, n, id); process(o, n); } };
HOOK_DEFINE_TRAMPOLINE(HandheldHook) { static void Callback(nn::hid::NpadHandheldState* o, int n, const u32& id) { Orig(o, n, id); process(o, n); } };
HOOK_DEFINE_TRAMPOLINE(JoyDualHook) { static void Callback(nn::hid::NpadJoyDualState* o, int n, const u32& id) { Orig(o, n, id); process(o, n); } };

void install() {
  FullKeyHook::InstallAtSymbol("_ZN2nn3hid13GetNpadStatesEPNS0_16NpadFullKeyStateEiRKj");
  HandheldHook::InstallAtSymbol("_ZN2nn3hid13GetNpadStatesEPNS0_17NpadHandheldStateEiRKj");
  JoyDualHook::InstallAtSymbol("_ZN2nn3hid13GetNpadStatesEPNS0_16NpadJoyDualStateEiRKj");
}
}  // namespace sd::pad
