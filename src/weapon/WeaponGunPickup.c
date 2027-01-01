/*
 * Project I.G.I. (2000) - decompiled function 0045FFC0
 *
 * Name      : WeaponGunPickup
 * Module    : weapon
 * Signature : void WeaponGunPickup(Human * human2, int * msg)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "weapon.h"
#include "../us_guest_types.h"

void WeaponGunPickup(Human * human2, int * msg)
{
  int32_t human_address = (int32_t)igi_guest_addr((const void *)(human2));
  GuestHuman *human = (GuestHuman *)igi_ptr((uintptr_t)human_address);
  int32_t * message = (int32_t *)igi_ptr((uintptr_t)(msg));
  GuestGun *gun;
  char charValue2;
  uint32_t type;

  if (human->dead == 0) {
    gun = (GuestGun *)igi_ptr((uintptr_t)human->task.head);
    if (gun->object.task.next != 0) {
      while (gun != (GuestGun *)0x0) {
        type = Gun_GetType();
        charValue2 = TaskType_IsA((uint16_t)((int16_t)gun->object.task.type), (uint16_t)(type));
        if (((charValue2 != '\0') && (gun->wt != 0)) &&
           (*(int32_t *)igi_ptr((uintptr_t)gun->wt) == *message)) {
          if (gun->ammoType != 0) {
            AmmoList_Add(&human->ammoList, (int)(*(uint32_t *)igi_ptr((uintptr_t)gun->ammoType)), (int)(message[1]));
          }
          goto label_00460053;
        }
        gun = (GuestGun *)igi_ptr((uintptr_t)gun->object.task.next);
        if ((gun == (GuestGun *)0x0) || (gun->object.task.next == 0)) break;
      }
    }
    Gun_New(human_address,0,*message,message[1],1);
label_00460053:
    Sound_PlayDefined(string_weaponpickup_1_0053f410,0,0);
  }
  return;

}
