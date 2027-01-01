/*
 * Project I.G.I. (2000) - decompiled function 0043D6E0
 *
 * Name      : Elevator_Move
 * Module    : world
 * Signature : void Elevator_Move(Elevator * elevator)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void Elevator_Move(Elevator * elevator)
{
  int32_t entry = (int32_t)igi_guest_addr((const void *)(elevator));
  GuestElevator *self = (GuestElevator *)igi_ptr((uintptr_t)(elevator));
  float floatValue1;
  int32_t waypointCount;
  long double lengthTo;
  long double floatValue4;
  long double floatValue5;

  if (self->graph != -1) {
    SplineObj_GetLength(self->graph);
    waypointCount = SplineObj_GetWaypointCount((int)(self->graph));
    if (waypointCount != 0) {
      lengthTo = (long double)SplineObj_GetLengthTo(self->graph, self->wanted);
      floatValue4 = lengthTo - (long double)self->height;
      floatValue5 = floatValue4;
      if (floatValue4 < (long double)0.0) {
        floatValue5 = -floatValue4;
      }
      if ((long double)16384.0 <= floatValue5) {
        if (self->maxSpeed <= self->speed) {
          if ((self->maxSpeed < self->speed) &&
             (floatValue1 = self->speed - self->accel,
             self->speed = floatValue1, floatValue1 < self->maxSpeed)) {
            self->speed = self->maxSpeed;
          }
        }
        else {
          floatValue1 = self->accel + self->speed;
          self->speed = floatValue1;
          if (self->maxSpeed < floatValue1) {
            self->speed = self->maxSpeed;
          }
        }
      }
      else {
        floatValue5 = floatValue4;
        if (floatValue4 < (long double)0.0) {
          floatValue5 = -floatValue4;
        }
        floatValue5 = floatValue5 * (long double)self->maxSpeed * (long double)6.1035156e-05;
        self->speed = (float)floatValue5;
        if (floatValue5 <= (long double)0.1) {
          floatValue5 = (long double)0.1;
        }
        self->speed = (float)floatValue5;
      }
      floatValue1 = self->speed * 136.53334;
      if (floatValue4 <= (long double)0.001) {
        if ((floatValue4 < (long double)-0.001) &&
           (floatValue5 = (long double)self->height - (long double)floatValue1, lengthTo <= floatValue5)) {
          self->height = (float)floatValue5;
          Elevator_UpdatePlace((Elevator *)(uintptr_t)(entry));
          Elevator_MoveChildren((Elevator *)(uintptr_t)(entry));
          return;
        }
      }
      else {
        floatValue5 = (long double)floatValue1 + (long double)self->height;
        if (floatValue5 <= lengthTo) {
          self->height = (float)floatValue5;
          Elevator_UpdatePlace((Elevator *)(uintptr_t)(entry));
          Elevator_MoveChildren((Elevator *)(uintptr_t)(entry));
          return;
        }
      }
      self->height = (float)lengthTo;
      Elevator_UpdatePlace((Elevator *)(uintptr_t)(entry));
      Elevator_MoveChildren((Elevator *)(uintptr_t)(entry));
    }
  }
  return;

}
