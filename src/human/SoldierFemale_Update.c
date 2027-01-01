/*
 * Project I.G.I. (2000) - decompiled function 004550B0
 *
 * Name      : SoldierFemale_Update
 * Module    : human
 * Signature : void SoldierFemale_Update(Soldier * soldier)
 * Evidence  : CFG gate PASS, structural score 0.667, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void SoldierFemale_Update(Soldier * soldier)
{
  int32_t human = (int32_t)igi_guest_addr((const void *)(soldier));
  GuestSoldier *humanView = (GuestSoldier *)igi_ptr((uintptr_t)(human));
  float * floatPtr1;
  float floatValue2;
  float floatValue3;
  float floatValue4;
  uint32_t ground;
  long double moveScale;

  Soldier_EnsureWeapon((Human *)(uintptr_t)((Human *)0));
  Human_UpdatePlatformMove((Human *)(uintptr_t)(human));
  StateMachine_Update((StateMachine *)(uintptr_t)(human + 0x2ec), (void *)(uintptr_t)(human));
  if (humanView->human.input[20] != 0.0) {
    humanView->run = humanView->run ^ 1;
  }
  *(uint32_t *)(human + 0x2f4) = *(uint32_t *)(human + 0x2f4) & 0xfffeffff;
  Human_UpdateBody((Human *)(uintptr_t)((Human *)0));
  HumanView_UpdateView((HumanView *)(uintptr_t)(humanView->human.view), (Human *)(uintptr_t)(human));
  floatPtr1 = (float *)(human + 0x520);
  humanView->human.frozen = 1;
  BoneObj_GetRootMotion((float *)(uintptr_t)(human + 0x514), (float *)(uintptr_t)(floatPtr1), (BoneObj *)(uintptr_t)(human + 0x68));
  if (humanView->human.exactMotion == '\0') {
    moveScale = (long double)1.0;
    if ((humanView->human.ai != 0) && (*(int32_t *)(humanView->human.ai + 0x3d38) == 4)) {
      moveScale = (long double)HumanPlayer_GetMoveScale();
    }
    *floatPtr1 = (float)(moveScale * (long double)*floatPtr1);
    humanView->human.delta[1] = (float)(moveScale * (long double)humanView->human.delta[1]);
    humanView->human.delta[2] = (float)(moveScale * (long double)humanView->human.delta[2]);
  }
  floatValue2 = *floatPtr1;
  floatValue3 = humanView->human.delta[1];
  floatValue4 = *floatPtr1;
  *floatPtr1 = humanView->human.matrix.m[0] * *floatPtr1 +
            humanView->human.matrix.m[1] * humanView->human.delta[1] +
            humanView->human.matrix.m[2] * humanView->human.delta[2];
  humanView->human.delta[1] =
       humanView->human.matrix.m[3] * floatValue2 +
       humanView->human.matrix.m[4] * humanView->human.delta[1] +
       humanView->human.matrix.m[5] * humanView->human.delta[2];
  humanView->human.delta[2] =
       humanView->human.matrix.m[6] * floatValue4 +
       humanView->human.matrix.m[7] * floatValue3 + humanView->human.matrix.m[8] * humanView->human.delta[2]
  ;
  Human_FireAnimTrigger((Human *)(uintptr_t)((Human *)0));
  if (humanView->human.attach == 0) {
    Human_UpdateMove((Human *)(uintptr_t)((Human *)0));
  }
  else {
    Human_MoveOnPlatform((Human *)(uintptr_t)((Human *)0));
  }
  HumanView_UpdateBody((HumanView *)(uintptr_t)(humanView->human.view), (Human *)(uintptr_t)(human));
  Human_UpdateWeapon((Human *)(uintptr_t)(human));
  Human_SendPosition((Human *)(uintptr_t)(human));
  SoldierFemale_Footstep((Soldier *)(uintptr_t)(human));
  floatValue2 = humanView->human.vel[2];
  if (humanView->human.vel[2] < 0.0) {
    floatValue2 = -floatValue2;
  }
  Human_printf(human,string_Speed_Z_m_s_2f_0053909c,(double)(floatValue2 * 0.00024414062 * 30.0));
  ground = Human_GetGround(human);
  Human_printf(human,string_Ground_task_x_00539088,ground);
  Human_printf(human,string_Attach_task_x_00539074,humanView->human.attach);
  Human_printf(human,string_Delta_move_pos_X_2f_0053905c,(double)humanView->human.movePos[0]);
  Human_printf(human,string_Delta_move_pos_Y_2f_00539044,(double)humanView->human.movePos[1]);
  Human_printf(human,string_Delta_move_pos_Z_2f_0053902c,(double)humanView->human.movePos[2]);
  Human_printf(human,string_Delta_move_Alpha_2f_00539014,(double)humanView->human.moveAngle[0]);
  Human_printf(human,string_Delta_move_Beta_2f_00538ffc,(double)humanView->human.moveAngle[1]);
  Human_printf(human,string_Delta_move_Gamma_2f_00538fe4,(double)humanView->human.moveAngle[2]);
  Human_printf(human,string_Distance_to_ground_from_feet_00538fbc,
                 humanView->human.groundDistance * 0.000244140625);
  Human_printf(human,string_Ground_angle_3f_00538fa8,
                 (double)(humanView->human.slopeAngle * 57.295776));
  Human_printf(human,string_Delta_translation_X_2f_00538f8c,(double)*floatPtr1);
  Human_printf(human,string_Delta_translation_Y_2f_00538f70,(double)humanView->human.delta[1]);
  Human_printf(human,string_Delta_translation_Z_2f_00538f54,(double)humanView->human.delta[2]);
  if ((*(uint8_t *)(human + 0x2f4) & 4) != 0) {
    Human_printf(human,string_Ground_00538f48);
  }
  return;

}
