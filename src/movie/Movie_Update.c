/*
 * Project I.G.I. (2000) - decompiled function 00490D10
 *
 * Name      : Movie_Update
 * Module    : movie
 * Signature : char Movie_Update(Movie * movie)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "movie.h"

char Movie_Update(Movie * movie)
{
  uint32_t * matrix = (uint32_t *)igi_ptr((uintptr_t)(movie));
  GuestMovie *movieView = (GuestMovie *)matrix;
  char playing;
  char extraOutAL;
  uint32_t uintValue2;
  int32_t intValue3;
  uint3 extraOutVar;
  uint3 extraOutVar00;
  uint3 uintValue4;
  uint32_t uintValue5;
  uint8_t localVar_58 [88];

  if (movieView->baseTime == 0) {
    uintValue2 = Timer_GetMs();
    movieView->baseTime = (int32_t)uintValue2;
  }
  else {
    intValue3 = Timer_GetMs();
    movieView->currentTime = (intValue3 - movieView->startTime) - movieView->baseTime;
  }
  if (movieView->voice != 0) {
    playing = Voice_IsPlaying((Voice *)(uintptr_t)(movieView->voice));
    movieView->flag29 = playing;
    if (playing == '\0') {
      Voice_Stop((Voice *)(uintptr_t)(movieView->voice));
      Voice_Free((Voice *)(uintptr_t)(movieView->voice));
      movieView->voice = 0;
    }
    else {
      intValue3 = ((uint32_t)movieView->currentTime * 0x3c) / 1000 - movieView->field14;
      if (intValue3 != 0) {
        do {
          SoundParams_Init((SoundParams *)(uintptr_t)(localVar_58));
          Voice_SetParams((Voice *)(uintptr_t)(movieView->voice), (SoundParams *)(uintptr_t)(localVar_58));
          intValue3 = intValue3 + -1;
          movieView->field14 = movieView->field14 + 1;
        } while (intValue3 != 0);
      }
    }
  }
  intValue3 = Timer_GetMs();
  uintValue2 = movieView->duration;
  uintValue5 = (intValue3 - movieView->startTime) - movieView->baseTime;
  movieView->currentTime = (int32_t)uintValue5;
  if (uintValue5 < uintValue2) {
    uintValue2 = movieView->currentFrame;
    uintValue5 = ((movieView->fieldB8 / movieView->fieldB4) * uintValue5) / 1000;
    if (uintValue2 != uintValue5) {
      if (uintValue2 == 0xffffffff) {
        intValue3 = Movie_ReadFrame(matrix,uintValue5,0);
        if ((char)intValue3 == '\0') {
          return (char)(intValue3);
        }
      }
      else if (uintValue5 - uintValue2 == 1) {
        intValue3 = Movie_ReadFrame(matrix,uintValue5,0);
        if ((char)intValue3 == '\0') {
          return (char)(intValue3);
        }
      }
      else {
        do {
          Movie_ReadFrame(matrix,uintValue2 + 1,0x80000000);
          uintValue4 = extraOutVar;
          if (extraOutAL == '\0') goto label_00490e80;
          uintValue2 = movieView->currentFrame;
        } while (uintValue2 != uintValue5);
      }
      Movie_Draw((Movie *)(uintptr_t)(matrix));
      uintValue4 = extraOutVar00;
      goto label_00490e66;
    }
  }
  else {
    movieView->flag28 = 0;
  }
  uintValue4 = (uint3)(uintValue2 >> 8);
  if ((movieView->flag29 == '\0') && ((char)movieView->flag28 == '\0')) {
label_00490e80:
    return (char)((uint32_t)uintValue4 << 8);
  }
label_00490e66:
  return (char)(((uint32_t)(((uint64_t)(uintValue4) << 8) | ((uint64_t)(1) & 0xFFULL))));

}
