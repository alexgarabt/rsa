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
int bn_zeroize(bigint_t *a);        /* write zeros into allocated limbs */
int bn_wipe_free(bigint_t *a);      /* Zeroize then free (alias of bn_free that returns status) */

/*
 * Copy/Assign
 * - dst: must be allocated
 */
int bn_copy(const bigint_t *src, bigint_t *dst);

/*
 * Normalize
 * drop leading zero limbs (keeps value canonical)
 */
int bn_normalize(bigint_t *a);

/* Comparison*/
int bn_cmp(const bigint_t *a, const bigint_t *b); /* -1 if a<b, 0 if equal, +1 if a>b */
int bn_is_zero(const bigint_t *a);                /*  1 if zero, 0 otherwise */

/* Wrappers */
static inline int bn_lt(const bigint_t *a, const bigint_t *b) { return bn_cmp(a, b) < 0; }
static inline int bn_lte(const bigint_t *a, const bigint_t *b) { return bn_cmp(a, b) <= 0; }
static inline int bn_gt(const bigint_t *a, const bigint_t *b) { return bn_cmp(a, b) > 0; }
static inline int bn_gte(const bigint_t *a, const bigint_t *b) { return bn_cmp(a, b) >= 0; }

/*
 * Basic arithmetic
 * Caller provide *dst (allocated)
 */
int bn_add(const bigint_t *a, const bigint_t *b, bigint_t *dst);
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
