/*
 * Project I.G.I. (2000) - decompiled function 004ED010
 *
 * Name      : InputPort_InputHandler
 * Module    : inputport
 * Signature : void InputPort_InputHandler(InputState * inputState)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 4/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "inputport.h"
#include "../us_guest_types.h"

void InputPort_InputHandler(InputState * inputState)
{
  int32_t state_object = (int32_t)igi_guest_addr((const void *)(inputState));
  GuestInputState *input = (GuestInputState *)igi_ptr((uintptr_t)state_object);
  float axis_value;
  uint32_t binding_kind;
  GuestInputBinding *binding;
  GuestInputPort *port = (GuestInputPort *)igi_ptr((uintptr_t)(0x00BC20A0u + (uint32_t)g_input_port_index * 0xB0u));
  uint32_t pressed_mask;
  int32_t binding_count;
  float analog_w;
  float analog_x;
  float analog_z;
  float analog_y;

  pressed_mask = 0;
  binding_count = port->count;
  binding = (GuestInputBinding *)igi_ptr((uintptr_t)port->bindings);
  analog_x = 0.0;
  analog_y = 0.0;
  analog_z = 0.0;
  if (0 < binding_count) {
    do {
      binding_kind = (uint32_t)binding->device;
      if (binding_kind == 1) {
        if ((((const uint8_t *)igi_ptr(0x00C28C62u))[binding->key] & 0x80) != 0) goto label_004ed081;
      }
      else {
        if (binding_kind == 2) {
          binding_kind = binding->key & (&globalData_00bcaa20)[g_input_port_index * 10];
        }
        else {
          if (binding_kind != 3) goto label_004ed083;
          binding_kind = binding->key & globalData_00c28f8c;
        }
        if (binding_kind != 0) {
label_004ed081:
          pressed_mask = pressed_mask | binding->bits;
        }
      }
label_004ed083:
      binding = binding + 1;
      binding_count = binding_count + -1;
    } while (binding_count != 0);
  }
  if (port->analog == 2) {
    analog_x = (float)(&globalData_00bcaa0c)[g_input_port_index * 10];
    analog_y = (float)(&globalData_00bcaa18)[g_input_port_index * 10];
    analog_z = (float)(&globalData_00bcaa1c)[g_input_port_index * 10];
    analog_w = (float)(&globalData_00bcaa08)[g_input_port_index * 10];
  }
  else {
    analog_w = 0.0;
    if (port->analog == 3) {
      analog_x = globalData_00c28f88;
      analog_w = _globalData_00c28f84;
    }
  }
  if ((pressed_mask & 0x10) == 0) {
    if ((pressed_mask & 0x20) == 0) {
      if (0.0 <= port->axis[0]) {
        if ((0.0 < port->axis[0]) &&
           (axis_value = port->axis[0],
           port->axis[0] = axis_value - port->ret[0],
           axis_value - port->ret[0] < 0.0)) goto label_004ed26f;
      }
      else {
        axis_value = port->axis[0];
        port->axis[0] = port->ret[0] + axis_value;
        if (0.0 < port->ret[0] + axis_value) {
label_004ed26f:
          port->axis[0] = 0;
        }
      }
    }
    else if (port->limit[0] <= port->axis[0]) {
      if ((port->limit[0] < port->axis[0]) &&
         (axis_value = port->axis[0],
         port->axis[0] = axis_value - port->accel[0],
         axis_value - port->accel[0] < port->limit[0])) {
        port->axis[0] = port->limit[0];
      }
    }
    else {
      axis_value = port->axis[0];
      port->axis[0] = port->accel[0] + axis_value;
      if (port->limit[0] < port->accel[0] + axis_value) {
        port->axis[0] = port->limit[0];
      }
    }
  }
  else if (-port->limit[0] <= port->axis[0]) {
    if (-port->limit[0] < port->axis[0]) {
      axis_value = port->axis[0];
      port->axis[0] = axis_value - port->accel[0];
      if (axis_value - port->accel[0] < -port->limit[0]) {
        port->axis[0] = -port->limit[0];
      }
    }
  }
  else {
    axis_value = port->axis[0];
    port->axis[0] = port->accel[0] + axis_value;
    if (-port->limit[0] < port->accel[0] + axis_value) {
      port->axis[0] = -port->limit[0];
    }
  }
  if ((pressed_mask & 0x40) == 0) {
    if ((pressed_mask & 0x80) == 0) {
      if (0.0 <= port->axis[1]) {
        if ((port->axis[1] <= 0.0) ||
           (axis_value = port->axis[1],
           port->axis[1] = axis_value - port->ret[1],
           0.0 <= axis_value - port->ret[1])) goto label_004ed420;
      }
      else {
        axis_value = port->axis[1];
        port->axis[1] = port->ret[1] + axis_value;
        if (port->ret[1] + axis_value <= 0.0) goto label_004ed420;
      }
      port->axis[1] = 0;
    }
    else if (port->limit[0] <= port->axis[1]) {
      if ((port->limit[0] < port->axis[1]) &&
         (axis_value = port->axis[1],
         port->axis[1] = axis_value - port->accel[1],
         axis_value - port->accel[1] < port->limit[0])) {
        port->axis[1] = port->limit[0];
      }
    }
    else {
      axis_value = port->axis[1];
      port->axis[1] = port->accel[1] + axis_value;
      if (port->limit[0] < port->accel[1] + axis_value) {
        port->axis[1] = port->limit[0];
      }
    }
  }
  else if (-port->limit[0] <= port->axis[1]) {
    if (-port->limit[0] < port->axis[1]) {
      axis_value = port->axis[1];
      port->axis[1] = axis_value - port->accel[1];
      if (axis_value - port->accel[1] < -port->limit[0]) {
        port->axis[1] = -port->limit[0];
      }
    }
  }
  else {
    axis_value = port->axis[1];
    port->axis[1] = port->accel[1] + axis_value;
    if (-port->limit[0] < port->accel[1] + axis_value) {
      port->axis[1] = -port->limit[0];
    }
  }
label_004ed420:
  analog_w = analog_w + port->axis[0];
  analog_x = analog_x + port->axis[1];
  if (-1.0 <= analog_w) {
    if (1.0 < analog_w) {
      analog_w = 1.0;
    }
  }
  else {
    analog_w = -1.0;
  }
  if (-1.0 <= analog_x) {
    if (1.0 < analog_x) {
      analog_x = 1.0;
    }
  }
  else {
    analog_x = -1.0;
  }
  analog_y = analog_y + port->axis[2];
  axis_value = port->axis[3];
  if (0.0 <= analog_y) {
    if (1.0 < analog_y) {
      analog_y = 1.0;
    }
  }
  else {
    analog_y = 0.0;
  }
  input->x = analog_w;
  input->bits = pressed_mask;
  input->throttle = analog_y;
  input->y = analog_x;
  input->rudder = analog_z + axis_value;
  return;

}
