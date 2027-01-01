/*
 * Project I.G.I. (2000) - decompiled function 00509A40
 *
 * Name      : Joystick_EnumDevice
 * Module    : joystick
 * Signature : uint32_t Joystick_EnumDevice(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "joystick.h"
#include "../us_guest_types.h"

uint32_t Joystick_EnumDevice(void)
{
  int32_t intValue1;
  int32_t * ptrVal2;
  uint32_t hWnd;
  uint32_t * uintPtr4;
  uint8_t * stackUintPtr_60;
  uint32_t * stackUintPtr_5c;
  uint8_t stackBytes_4e [14];

  GuestComObject *directInput = (GuestComObject *)igi_ptr((uintptr_t)g_joy_di);
  intValue1 = (**(CodePointer **)((directInput->vtable + 0xc)))();
  if (intValue1 < 0) {
    Error_Show((const char *)(uintptr_t)(""));
    do {
                    // WARNING: Do nothing block with infinite loop
    } while( true );
  }
  stackUintPtr_5c = &globalData_00a7b4e0 + g_joy_count;
  stackUintPtr_60 = &g_iid_i_direct_input_device2_a;
  intValue1 = (**(CodePointer **)(uintptr_t)(int64_t)(**(uint32_t **)(&globalData_00a7b2e0 + g_joy_count * 4)))
                    (*(uint32_t **)(&globalData_00a7b2e0 + g_joy_count * 4));
  (**(CodePointer **)(uintptr_t)(int64_t)((**(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4) + 8)))
            (*(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4));
  if (intValue1 < 0) {
    Error_Show((const char *)(uintptr_t)(string_Failed_to_obtain_interface_0054e998));
    do {
                    // WARNING: Do nothing block with infinite loop
    } while( true );
  }
  intValue1 = (**(CodePointer **)(uintptr_t)(int64_t)((*(int32_t *)(&globalData_00a7b4e0)[g_joy_count] + 0x2c)))
                    ((int32_t *)(uintptr_t)(int64_t)((&globalData_00a7b4e0)[g_joy_count]),&g_df_di_joystick);
  if (-1 < intValue1) {
    ptrVal2 = (int32_t *)(uintptr_t)(int64_t)((&globalData_00a7b4e0)[g_joy_count]);
    intValue1 = *ptrVal2;
    hWnd = AppContext_GethWnd(5);
    intValue1 = (**(CodePointer **)(intValue1 + 0x34))(ptrVal2,hWnd);
    if (intValue1 < 0) {
      (**(CodePointer **)(uintptr_t)(int64_t)((*(int32_t *)(&globalData_00a7b4e0)[g_joy_count] + 8)))((int32_t *)(uintptr_t)(int64_t)((&globalData_00a7b4e0)[g_joy_count]))
      ;
      (&globalData_00a7b4e0)[g_joy_count] = 0;
      return 1;
    }
    uintPtr4 = &globalData_0054e8ac;
    do {
      intValue1 = (**(CodePointer **)(uintptr_t)(int64_t)((**(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4) + 0x18)))
                        (*(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4),4,stackBytes_4e + 0xe);
      if (intValue1 != 0) {
        if (intValue1 != -0x7ff8fffe) goto label_00509c95;
        *uintPtr4 = 0;
      }
      uintPtr4 = uintPtr4 + 2;
    } while ((int32_t)uintPtr4 < 0x54e8ec);
    (**(CodePointer **)(uintptr_t)(int64_t)((**(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4) + 0x18)))
              (*(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4),9,stackBytes_4e + -6);
    (**(CodePointer **)(uintptr_t)(int64_t)((**(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4) + 0x18)))
              (*(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4),6,&stackUintPtr_60);
    uintPtr4 = &globalData_0054e8a8;
    do {
      if (uintPtr4[1] != 0) {
        intValue1 = (**(CodePointer **)(uintptr_t)(int64_t)((**(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4) + 0x18)))
                          (*(int32_t **)(&globalData_00a7b2e0 + g_joy_count * 4),5,stackBytes_4e + -6);
        if (intValue1 != 0) goto label_00509c95;
      }
      uintPtr4 = uintPtr4 + 2;
      if (0x54e8e7 < (int32_t)uintPtr4) {
        g_joy_count = g_joy_count + 1;
        return 1;
      }
    } while( true );
  }
  ptrVal2 = (int32_t *)(uintptr_t)(int64_t)((&globalData_00a7b4e0)[g_joy_count]);
label_00509b01:
  (**(CodePointer **)(*ptrVal2 + 8))(ptrVal2);
  (&globalData_00a7b4e0)[g_joy_count] = 0;
  return 1;
label_00509c95:
  ptrVal2 = (int32_t *)(uintptr_t)(int64_t)((&globalData_00a7b4e0)[g_joy_count]);
  goto label_00509b01;
}
