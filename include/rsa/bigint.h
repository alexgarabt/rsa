/*
 * Public bigint API
 *  All functions return error codes (int): {0 -> success, (-x) -> error}
 *  Caller allocates outputs bn_new()/bn_new_size() or reuse existing ones
 */

#include <stddef.h>
#include <stdint.h>

/* bigint type */
typedef struct bigint bigint_t;

/* Error codes */
enum {
    BN_OK = 0,
    BN_ERR_OOM = -1,
    BN_ERR_RANGE = -2,
    BN_ERR_INVALID = -3,
    BN_ERR_DIVZERO = -4,
    BN_ERR_NOT_PRIME = -5
};

/* Construction desctruction */
bigint_t *bn_new(void);             /* Allocate empty BigInt (value 0) */
bigint_t *bn_new_size(size_t bits); /* Allocate BigInt able to represent 'bits' bits */
void bn_free(bigint_t *b);          /* Zeroize and free */
int bn_wipe_free(bigint_t *a);      /* Zeroize then free (alias of bn_free that returns status) */

/**
 * Brief Copies the value of a big integer.
 *
 * Copies the value from `src` into `dst`.
 * The caller is responsible for ensuring `dst` is a valid,
 * initialized big integer.
 *
 * @param[in]  (src) The source big integer to copy from.
 * @param[out] (dst) The destination big integer to copy to.
 * @return
 *   - `BN_OK` on success.
 *   - `BN_ERR_INVALID` if `src` or `dst` is NULL.
 *   - `BN_ERR_OOM` if memory reallocation fails.
 */
int bn_copy(const bigint_t *src, bigint_t *dst);

/**
 * Compares two big integers.
 *
 * This function compares `a` and `b` and stores the result in `*result`.
 *
 * @param[in]  a       The first operand
 * @param[in]  b       The second operand
 * @param[out] result  Pointer to an integer where the result is stored:
 *                     - `*result = -1` if a < b
 *                     - `*result =  0` if a == b
 *                     - `*result =  1` if a > b
 * @return
 *   - `BN_OK` on successful comparison.
 *   - `BN_ERR_INVALID` if `a`, `b`, or `result` is NULL.
 */
int bn_cmp(const bigint_t *a, const bigint_t *b, int *result);

/* Wrappers `bn_cmp`, 1 true or 0 false */

static inline int bn_lt(const bigint_t *a, const bigint_t *b) {
    int result = 0;
    if (bn_cmp(a, b, &result) == BN_OK) return result < 0;
    return 0;
}
static inline int bn_lte(const bigint_t *a, const bigint_t *b) {
    int result = 0;
    if (bn_cmp(a, b, &result) == BN_OK) return result <= 0;
    return 0;
}
static inline int bn_gt(const bigint_t *a, const bigint_t *b) {
    int result = 0;
    if (bn_cmp(a, b, &result) == BN_OK) return result > 0;
    return 0;
}
static inline int bn_gte(const bigint_t *a, const bigint_t *b) {
    int result = 0;
    if (bn_cmp(a, b, &result) == BN_OK) return result >= 0;
    return 0;
}
static inline int bn_eq(const bigint_t *a, const bigint_t *b) {
    int result = 0;
    if (bn_cmp(a, b, &result) == BN_OK) return result == 0;
    return 0;
}
static inline int bn_neq(const bigint_t *a, const bigint_t *b) {
    int result = 0;
    if (bn_cmp(a, b, &result) == BN_OK) return result != 0;
    return 0;
}

/**
 * Checks if a big integer is equal to zero.
 *
 * @param[in]  a       The big integer to check.
 * @param[out] result  Pointer to an integer where the result is stored:
 *                     - `*result = 1` if a is zero.
 *                     - `*result = 0` if a is not zero.
 * @return
 *   - `BN_OK` on success.
 *   - `BN_ERR_INVALID` if `a` or `result` is NULL.
 */
int bn_is_zero(const bigint_t *a, int *result); /*  1 if zero, 0 otherwise */

/**
 * Adds two big integers (dst = a + b).
 * The final result stored in 'dst' is always normalized.
 *
 * @warning This function is not alias-safe. The `dst` pointer must not be the
 *          same as the `a` or `b` pointers. For example, calling
 *          `bn_add(a, b, a)` will lead to undefined behavior.
 *
 * @param[in]  a   The first operand.
 * @param[in]  b   The second operand.
 * @param[out] dst The big integer to store the result.
 * @return
 *   - `BN_OK` on success.
 *   - `BN_ERR_INVALID` if any of the input pointers are NULL.
 *   - `BN_ERR_OOM` if memory allocation for the result fails.
 */
int bn_add(const bigint_t *a, const bigint_t *b, bigint_t *dst);

/**
 * Subtracts one big integer from another (dst = a - b).
 *
 * @warning This function is not alias-safe. The `dst` pointer must not be the
 *          same as the `a` or `b` pointers.
 *
 * @param[in]  a   The first operand (minuend).
 * @param[in]  b   The second operand (subtrahend).
 * @param[out] dst The big integer to store the result.
 * @return
 *   - `BN_OK` on success.
 *   - `BN_ERR_INVALID` if any of the inputs are NULL.
 *   - Or any other error code propagated from underlying functions.
 */
int bn_sub(const bigint_t *a, const bigint_t *b, bigint_t *dst);
int bn_mul(const bigint_t *a, const bigint_t *b, bigint_t *dst);

/*
 * Integer division
 *  - {q = a / b, r = a % b}
 *  - (q) or (r) may be NULL if not needed.
 * Error: BN_ERR_DIVZERO if b == 0
 */
int bn_divmod(const bigint_t *a, const bigint_t *b, bigint_t *q, bigint_t *r);
static inline int bn_div(const bigint_t *a, const bigint_t *b, bigint_t *q) {
    return bn_divmod(a, b, q, NULL);
}

/* Exponentiation  (a^e) --> dst */
int bn_pow_big(const bigint_t *a, const bigint_t *e, bigint_t *dst);
int bn_pow_u32(const bigint_t *a, uint32_t e, bigint_t *dst);

/* Modular arithmetic */
int bn_mod(const bigint_t *a, const bigint_t *m, bigint_t *dst);
int bn_mod_mul(const bigint_t *a, const bigint_t *b, const bigint_t *m, bigint_t *dst);
int bn_modexp(const bigint_t *base, const bigint_t *exp, const bigint_t *m, bigint_t *dst);

/* Modular inverse: inv such that (a * inv) % m == 1; returns BN_OK or BN_ERR_INVALID */
int bn_modinv(const bigint_t *a, const bigint_t *m, bigint_t *inv);

int bn_gcd(const bigint_t *a, const bigint_t *b, bigint_t *dst);
int bn_egcd(const bigint_t *a, const bigint_t *b, bigint_t *g, bigint_t *x, bigint_t *y);

/*
 * Fill with a uniformly random number of exactly 'bits' bits.
 * Returns BN_OK or BN_ERR_OOM etc.
 */
int bn_rand_bits(bigint_t *dst, size_t bits);

/* Fill with a uniform random integer in [lo, hi) if hi > lo.
 * Caller provides lo and hi as bigints.
 */
int bn_rand_between(bigint_t *dst, const bigint_t *lo, const bigint_t *hi);

/* Miller-Rabin probable prime test:
 * - rounds: number of bases to test (higher == more confidence)
 * Returns:
 *   1  -> probably prime
 *   0  -> composite
 *  <0  -> error
 */
int bn_is_probable_prime(const bigint_t *n, int rounds);

/* Generate a probable prime of 'bits' bits into dst (uses rounds MR tests) */
int bn_generate_prime(bigint_t *dst, size_t bits, int rounds);

/*
 * Utilities (I/O)
 */
int bn_set_u64(bigint_t *dst, uint64_t v);          /* Set *dst to (v) value */
int bn_get_u64(const bigint_t *src, uint64_t *dst); /* returns BN_ERR_RANGE if doesn't fit */

/*
 * Big-endian binary conversions (I2OSP / OS2IP)
 * - Reads 'inlen' bytes (big-endian) into dst
 * - Writes up to outlen bytes (big-endian). If outlen is too
 *   small, returns BN_ERR_RANGE. On success returns BN_OK.
 */
int bn_from_bytes(bigint_t *dst, const uint8_t *in, size_t inlen);
int bn_to_bytes(const bigint_t *src, uint8_t *dst, size_t outlen);

/* Hex conversions: dst buffer must be large enough (2*byte_len + 1 for `\0`) */
int bn_from_hex(bigint_t *dst, const char *hex);
int bn_to_hex(const bigint_t *src, char *dst, size_t outlen); /* outlen = buffer size */

/*
 * Utilities
 */
size_t bn_num_bits(const bigint_t *a); /* Return number of bits in |a| (0 for zero) */
size_t bn_limb_bits(void);             /* Return limb size and endian info if needed by users */
