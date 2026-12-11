/// @file
/// @brief Helpers for dealing with `agstrcanon`

#pragma once

#include <stddef.h>
#include <string.h>

/// how many bytes are needed to canonicalize the given string
static inline size_t agstrcanon_bytes(const char *str) {
  return 2 * strlen(str) + 3;
}
