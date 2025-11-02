#include <rsa/bigint.h>

#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/*
 * Chunk configuration
 * Use 64-bit chunks when __uint128_t is availave
 * Otherwise fallback to 32-bit chunks
 */
#if defined(__SIZEOF_INT128__)
typedef uint64_t chunk_t;
typedef __uint128_t dbl_chunk_t;
#define CHUNK_BITS 64
#else
typedef uint32_t chunk_t;
typedef uint64_t dbl_chunk_t;
#define CHUNK_BITS 64
#endif

#define CHUNK_BYTES (CHUNK_BITS / 8)

/*
 * Bigint structure, stores the integer in chunks, Little-endian chunks[0] is LSW.
 *
 * +-------+-------+-------+     +-------+-------+-------+
 * | uint  | uint  | uint  | ... |  uint | uint  | uint  |
 * +-------+-------+-------+     +-------+-------+-------+
 * Also store integer metadata:
 *    len  -> number of chunks used
 *    cap  -> allocated chunk capacity
 *    sign -> 0 non-negative, 1 negative
 */
struct bigint {
    chunk_t *chunks;
    size_t len;
    size_t cap;
    int sign;
};

/* Secure zeroing helper */
void bn_memzero(void *, size_t bytes);

/**
 * Ensures a big integer has at least a given capacity.
 *
 * If the current capacity is less than the required capacity, this function
 * attempts to reallocate the internal chunk array.
 *
 * @param[in,out] (b) The big integer to resize.
 * @param[in] (required_cap) The minimum number of limbs required.
 *
 * @return BN_OK on success, BN_ERR_OOM on allocation failure.
 */
static int bn_ensure_capacity(bigint_t *b, size_t required_cap);

/*
 * Normalize a big integer by droping leading zero limbs.
 *
 * @param[in,out] (a) The big integer to normalize. Cannot be NULL.
 * @return
 *   - `BN_OK` on success.
 *   - `BN_ERR_INVALID` if `a` is NULL.
 */
int bn_normalize(bigint_t *a);

/**
 * Adds the magnitudes of two big integers (unsigned addition).
 *
 * This is an internal helper function. It assumes 'res', 'a', and 'b' are
 * non-NULL.
 *
 * @param[out] res The big integer to store the result (a + b).
 * @param[in]  a   The first operand.
 * @param[in]  b   The second operand.
 * @return BN_OK on success, or BN_ERR_OOM on memory allocation failure.
 */
int bn_uadd_internal(const bigint_t *a, const bigint_t *b, bigint_t *dst);

/**
 * Subtracts the magnitudes of two big integers (unsigned subtraction).
 * This is an internal helper function that computes `dst = a - b`.
 * @warning It is a CRITICAL PRECONDITION that the magnitude of 'a' is
 *          greater than or equal to the magnitude of 'b'. The caller
 *          (e.g., bn_add, bn_sub) MUST ensure this by comparing them first.
 *
 * @param[in]  a   The first operand (minuend). Must be >= b.
 * @param[in]  b   The second operand (subtrahend).
 * @param[out] dst The big integer to store the result.
 * @return BN_OK on success, or BN_ERR_OOM on memory allocation failure.
 */
int bn_usub_internal(const bigint_t *a, const bigint_t *b, bigint_t *dst);
