/*
 * Project I.G.I. (2000) - decompiled function 0048F360
 *
 * Name      : AppMain_ParseCmdLineArgs
 * Module    : core
 * Signature : uint32_t AppMain_ParseCmdLineArgs(char * param1, GuestCodePointer param2)
 * Evidence  : CFG gate PASS, structural score 0.5, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 *
 * Retail copies the command line (strlen + 1 bytes, 0x0048F369-0x0048F396) into
 * a 512-byte frame buffer (`sub esp, 0x208` at 0x0048F360) and tokenizes that
 * copy with Crt_StringToken(0x004A5A0C). For every token, the prefix length is
 * compared first (`cmp edx, ecx; jb` at 0x0048F3D7, skip when the token is
 * shorter than the prefix), then the prefix bytes are compared case-insensitively
 * (lowercase 'a'..'z' folded by adding 0xe0, 0x0048F401-0x0048F415). On a match,
 * `call dword ptr [esp+0x224]` (0x0048F44E) invokes the second argument's value
 * -- the callback address itself, not the word it points at -- with the rest of
 * the token (`cmdLine + prefixLength`) as its single cdecl argument.
 *
 * All seven retail call sites push a constant function address: 0x00410360
 * HumanPlayer_SetUnlimitedAmmo, 0x00415B10 Game_ParseLevelArg, 0x0048F350
 * Main_ParseWindowCB, 0x0048F920 Main_ParseWinInputCB, 0x0048F930
 * Main_ParseGermanyCB, 0x0048F950 Main_ParseUSACB, 0x0048F960
 * Main_ParseHardcoreGermanCB. The callback is a guest code pointer, so the call
 * goes through igi_call_guest (NATIVE/GUEST/REFUSED). The tokenized copy lives
 * in a guest stack frame reserved with src_guest_stack_alloc(512), which
 * places it at entry_esp-0x200 -- retail's buffer address -- so the callback
 * receives a 32-bit guest address as retail's stack buffer does and
 * Crt_StringToken's scan position (0x00936060) ends on the same address.
 */
#include "core.h"

extern uint32_t src_guest_stack_alloc(uint32_t size);
extern void src_guest_stack_free(uint32_t size);

uint32_t AppMain_ParseCmdLineArgs(char * param1, GuestCodePointer param2)
{
  rt_native_method_enter(0x0048F360u, "AppMain_ParseCmdLineArgs", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(param1)), (uint64_t)(uint32_t)(param2));
  uint32_t cmdLineAddress = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(AppContext_GetCmdLine()))));
  uint32_t cmdLineLength = (uint32_t)strlen((const char *)igi_ptr((uintptr_t)cmdLineAddress)) + 1u;
  uint32_t lineCopyAddress = src_guest_stack_alloc(512u);
  char *lineCopy = (char *)igi_ptr((uintptr_t)lineCopyAddress);
  uint32_t tokenAddress;

  memcpy(lineCopy, igi_ptr((uintptr_t)cmdLineAddress), cmdLineLength);
  tokenAddress = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(Crt_StringToken((uintptr_t)(((uint8_t *)igi_ptr((uintptr_t)(lineCopy)))), (uintptr_t)((uint8_t *)igi_ptr((uintptr_t)0x00541D6Cu)))))));
  while (tokenAddress != 0u) {
    uint32_t tokenLength = (uint32_t)strlen((const char *)igi_ptr((uintptr_t)tokenAddress));
    uint32_t prefixLength = (uint32_t)strlen(param1);
    if (prefixLength <= tokenLength) {
      bool matched = true;
      for (uint32_t index = 0u; index < prefixLength; index++) {
        char tokenChar = (char)*(const char *)igi_ptr((uintptr_t)(tokenAddress + index));
        char prefixChar = param1[index];
        if (tokenChar >= 'a' && tokenChar <= 'z') {
          tokenChar = (char)(tokenChar - 0x20);
        }
        if (prefixChar >= 'a' && prefixChar <= 'z') {
          prefixChar = (char)(prefixChar - 0x20);
        }
        if (tokenChar != prefixChar) {
          matched = false;
          break;
        }
      }
      if (matched) {
        uint32_t callbackArguments[1] = { tokenAddress + prefixLength };
        (void)igi_call_guest(param2, 1u, callbackArguments);
      }
    }
    tokenAddress = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(Crt_StringToken((uintptr_t)(0), (uintptr_t)((uint8_t *)igi_ptr((uintptr_t)0x00541D6Cu)))))));
  }
  src_guest_stack_free(512u);
  return tokenAddress;
}
