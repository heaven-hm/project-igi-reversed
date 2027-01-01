/*
 * Project I.G.I. (2000) - decompiled function 004ED5E0
 *
 * Name      : InputPort_Setup
 * Module    : inputport
 * Signature : void InputPort_Setup(int port_index, int binding_count, InputBinding * inputBinding, int analog_mode, float limit_x, float accel_x, float return_x, float limit_y, float accel_y, float return_y, float limit_z, float accel_z, float return_z, float limit_w, float accel_w, float return_w)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "inputport.h"
#include "../us_guest_types.h"

void InputPort_Setup(int port_index, int binding_count, InputBinding * inputBinding, int analog_mode, float limit_x, float accel_x, float return_x, float limit_y, float accel_y, float return_y, float limit_z, float accel_z, float return_z, float limit_w, float accel_w, float return_w)
{
  uint32_t count = (uint32_t)(binding_count);
  uint32_t bindings = (uint32_t)igi_guest_addr((const void *)(inputBinding));
  uint32_t analog = (uint32_t)(analog_mode);
  uint32_t limitX = (uint32_t)(limit_x);
  uint32_t accelX = (uint32_t)(accel_x);
  uint32_t retX = (uint32_t)(return_x);
  uint32_t limitY = (uint32_t)(limit_y);
  uint32_t accelY = (uint32_t)(accel_y);
  uint32_t retY = (uint32_t)(return_y);
  uint32_t limitZ = (uint32_t)(limit_z);
  uint32_t accelZ = (uint32_t)(accel_z);
  uint32_t retZ = (uint32_t)(return_z);
  uint32_t limitW = (uint32_t)(limit_w);
  uint32_t accelW = (uint32_t)(accel_w);
  uint32_t retW = (uint32_t)(return_w);
  GuestInputPort *inputPort = (GuestInputPort *)igi_ptr((uintptr_t)(0x00BC20A0u + (uint32_t)port_index * 0xB0u));

  inputPort->count = (int32_t)count;
  inputPort->bindings = bindings;
  inputPort->analog = (int32_t)analog;
  inputPort->axis[0] = 0.0f;
  inputPort->axis[1] = 0.0f;
  inputPort->axis[2] = 0.0f;
  inputPort->limit[0] = igi_bits_float(limitX);
  inputPort->limit[1] = igi_bits_float(limitX);
  inputPort->limit[2] = igi_bits_float(limitZ);
  inputPort->limit[3] = igi_bits_float(limitW);
  inputPort->accel[0] = igi_bits_float(accelX);
  inputPort->accel[1] = igi_bits_float(accelY);
  inputPort->accel[2] = igi_bits_float(accelZ);
  inputPort->accel[3] = igi_bits_float(accelW);
  inputPort->ret[0] = igi_bits_float(retX);
  inputPort->ret[1] = igi_bits_float(retY);
  inputPort->ret[2] = igi_bits_float(retZ);
  inputPort->ret[3] = igi_bits_float(retW);
  Controller_Setup((uint32_t *)&inputPort->state,InputPort_InputHandler);
  return;

}
