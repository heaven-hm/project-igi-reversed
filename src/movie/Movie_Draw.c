/*
 * Project I.G.I. (2000) - decompiled function 00490F10
 *
 * Name      : Movie_Draw
 * Module    : movie
 * Signature : char Movie_Draw(Movie * movie)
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

char Movie_Draw(Movie * movie)
{
  int32_t * matrix = (int32_t *)igi_ptr((uintptr_t)(movie));
  GuestMovie *movieView = (GuestMovie *)matrix;
  int32_t intValue1;
  int32_t intValue2;
  int32_t * ptrVal3;
  int32_t intValue4;
  int32_t intValue5;
  int32_t * ptrVal6;

  ptrVal3 = matrix;
  if (movieView->displayedFrame != movieView->currentFrame) {
    Movie_BlitFrame(matrix);
    if (movieView->showSubtitles != '\0') {
      intValue5 = movieView->currentTime;
      Frame_Reset();
      Scene_Select((Scene *)(uintptr_t)(movieView->scene), (int)(1));
      intValue1 = movieView->currentSubtitle;
      GuestMovieSubtitle *subtitle = &movieView->subtitles[intValue1];
      if (intValue1 < movieView->subtitleCount) {
        if (subtitle->fadeOutScaled + subtitle->endScaled +
            subtitle->startScaled < intValue5) {
          movieView->currentSubtitle = intValue1 + 1;
        }
        else {
          intValue2 = subtitle->startScaled;
          matrix = (int32_t *)0x3f800000;
          if (intValue2 <= intValue5) {
            if (subtitle->field0C != -1) {
              intValue4 = subtitle->fadeInScaled + intValue2;
              if (intValue5 < intValue4) {
                matrix = (int32_t *)(uintptr_t)(int64_t)((1.0 - (float)(intValue4 - intValue5) / (float)subtitle->fadeInScaled))
                ;
              }
            }
            if ((subtitle->field10 != -1) &&
               (subtitle->endScaled + intValue2 <= intValue5)) {
              matrix = (int32_t *)(uintptr_t)(int64_t)(((float)((subtitle->fadeOutScaled - intValue5) +
                                        subtitle->endScaled + intValue2) /
                               (float)subtitle->fadeOutScaled));
            }
            intValue5 = 0;
            if (0 < subtitle->lineCount) {
              ptrVal6 = (int32_t *)subtitle->textHandles;
              do {
                *(float *)(*ptrVal6 + 0x14) =
                     igi_pointer_float(matrix) * (float)subtitle->colorR * 128.0;
                *(float *)(*ptrVal6 + 0x18) =
                     igi_pointer_float(matrix) * (float)subtitle->colorG * 128.0;
                *(float *)(*ptrVal6 + 0x1c) =
                     igi_pointer_float(matrix) * (float)subtitle->colorB * 128.0;
                *(uint32_t *)(*ptrVal6 + 0x24) = *(uint32_t *)(*ptrVal6 + 0x24) | 0x80000;
                *(int32_t **)(*ptrVal6 + 0x10) = matrix;
                Text_DrawAlt((Text *)(uintptr_t)(*ptrVal6));
                intValue5 = intValue5 + 1;
                ptrVal6 = ptrVal6 + 1;
              } while (intValue5 < subtitle->lineCount);
            }
          }
        }
      }
      Scene_DrawAll();
      Debug_Log();
    }
    Display_SwapBuffers();
    movieView->displayedFrame = movieView->currentFrame;
  }
  return (char)(1);

}
