// Smallest possible test helper: CHECK reports the line, and the exit code says whether any failed.
#pragma once
#include <cstdio>

static int checksRun = 0, checksFailed = 0;

#define CHECK(cond)                                                    \
  do {                                                                 \
    ++checksRun;                                                       \
    if (!(cond)) {                                                     \
      ++checksFailed;                                                  \
      std::printf("%s:%d: %s: %s\n", __FILE__, __LINE__, __func__, #cond); \
    }                                                                  \
  } while (0)

static int checkResult() {
  std::printf("%d checks, %d failed\n", checksRun, checksFailed);
  return checksFailed ? 1 : 0;
}
