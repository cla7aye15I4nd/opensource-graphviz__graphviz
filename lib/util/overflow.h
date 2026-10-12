/// @file
/// @brief arithmetic overflow helpers
/// @ingroup cgraph_utils
///
/// Replace this with stdckdint.h when moving to C23.

#pragma once

#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** add two integers, checking for overflow
 *
 * @param a Operand 1
 * @param b Operand 2
 * @param res [out] Result on success
 * @return True if overflow would occur
 */
static inline bool sadd_overflow(int a, int b, int *res) {
  assert(res != NULL);

  // delegate to hardware optimized implementations where possible
#if defined(__clang__)
  return __builtin_sadd_overflow(a, b, res);
#elif defined(__GNUC__) && __GNUC__ > 4 // GCC ≥ 5
  return __builtin_sadd_overflow(a, b, res);
#endif

  if (a > 0 && INT_MAX - a < b) {
    return true;
  }
  if (a < 0 && INT_MIN - a > b) {
    return true;
  }

  *res = a + b;
  return false;
}

/// add two integers, clamping to lower and upper type bounds
///
/// @param a Operand 1
/// @param b Operand 2
/// @return The sum `a + b`, or `INT_MAX`/`INT_MIN` on overflow/underflow
static inline int sadd_saturate(int a, int b) {

  // overflow?
  if (b > 0 && INT_MAX - b < a) {
    return INT_MAX;
  }

  // underflow?
  if (b < 0 && INT_MIN - b > a) {
    return INT_MIN;
  }

  return a + b;
}

/// add two sizes, checking for overflow
///
/// @param a Operand 1
/// @param b Operand 2
/// @param res [out] Result on success
/// @return True if overflow would occur
static inline bool size_overflow(size_t a, size_t b, size_t *res) {
  assert(res != NULL);

  // delegate to hardware optimized implementations where possible
#if defined(__clang__)
  return __builtin_add_overflow(a, b, res);
#elif defined(__GNUC__) && __GNUC__ > 4 // GCC ≥ 5
  return __builtin_add_overflow(a, b, res);
#endif

  if (SIZE_MAX - a < b) {
    return true;
  }

  *res = a + b;
  return false;
}

/// add two 64-bit unsigned integers, checking for overflow
///
/// @param a Operand 1
/// @param b Operand 2
/// @param res [out] Result on success
/// @return True if overflow would occur
static inline bool u64add_overflow(uint64_t a, uint64_t b, uint64_t *res) {
  assert(res != NULL);

  // delegate to hardware optimized implementations where possible
#if defined(__clang__)
  return __builtin_add_overflow(a, b, res);
#elif defined(__GNUC__) && __GNUC__ > 4 // GCC ≥ 5
  return __builtin_add_overflow(a, b, res);
#endif

  if (UINT64_MAX - a < b) {
    return true;
  }

  *res = a + b;
  return false;
}

/// multiply two 64-bit unsigned integers, checking for overflow
///
/// @param a Operand 1
/// @param b Operand 2
/// @param res [out] Result on success
/// @return True if overflow would occur
static inline bool u64mul_overflow(uint64_t a, uint64_t b, uint64_t *res) {
  assert(res != NULL);

  // delegate to hardware optimized implementations where possible
#if defined(__clang__)
  return __builtin_mul_overflow(a, b, res);
#elif defined(__GNUC__) && __GNUC__ > 4 // GCC ≥ 5
  return __builtin_mul_overflow(a, b, res);
#endif

  if (a > 0 && UINT64_MAX / a < b) {
    return true;
  }

  *res = a * b;
  return false;
}

/// divide two double floating-point values, checking for overflow
///
/// @param n Division numerator
/// @param d Division denominator
/// @param res [out] Result on success
/// @return True if overflow would occur
static inline bool fdiv_overflow(double n, double d, double *res) {
  assert(res != NULL);

  const double r = n / d;

  // did we overflow?
  if (!isfinite(r)) {
    return true;
  }

  *res = r;
  return false;
}

/// divide two floating-point values, checking for overflow
///
/// @param n Division numerator
/// @param d Division denominator
/// @param res [out] Result on success
/// @return True if overflow would occur
static inline bool fdivf_overflow(float n, float d, float *res) {
  assert(res != NULL);

  const float r = n / d;

  // did we overflow?
  if (!isfinite(r)) {
    return true;
  }

  *res = r;
  return false;
}
