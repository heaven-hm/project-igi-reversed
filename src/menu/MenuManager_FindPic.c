/*
 * Project I.G.I. (2000) - decompiled function 00418D80
 *
 * Name      : MenuManager_FindPic
 * Module    : menu
 * Signature : Text * MenuManager_FindPic(MenuManager * menuManager, const char * text)
 * Evidence  : CFG gate PASS, structural score 0.0, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

Text * MenuManager_FindPic(MenuManager * menuManager, const char * text)
{
  GuestMenuManagerPics *pics = (GuestMenuManagerPics *)igi_ptr((uintptr_t)(menuManager));
  char * name = (char *)igi_ptr((uintptr_t)(text));
  int32_t intValue1;
  int32_t index;

  for (index = 0; index < pics->count; index++) {
    intValue1 = Crt_StringCompareInsensitive((uintptr_t)(((void *)igi_ptr((uintptr_t)(name)))), (uintptr_t)(((void *)igi_ptr((uintptr_t)(pics->elements[index].name)))));
    if (intValue1 == 0) {
      return ((Text *)igi_ptr((uintptr_t)(igi_guest_ptr(pics->elements[index].text))));
    }
  }
  return ((Text *)igi_ptr((uintptr_t)(igi_guest_ptr((uint32_t)(0)))));

}
