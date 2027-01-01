/*
 * Project I.G.I. (2000) - decompiled function 0041B840
 *
 * Name      : PictureBox_Shutdown
 * Module    : menu
 * Signature : void PictureBox_Shutdown(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"

void PictureBox_Shutdown(void)
{
  rt_native_method_enter(0x0041B840u, "PictureBox_Shutdown", 0u);

  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_picture_box_params)))));
  TaskType_Free(g_picture_box_type);
  g_picture_box_type = 0x181;
  return;

}
