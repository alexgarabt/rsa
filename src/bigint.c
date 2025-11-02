#include "bigint.h"

#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

bigint_t *bn_new(void) { return (bigint_t *)calloc(1, sizeof(bigint_t)); }

bigint_t *bn_new_size(size_t bits) {
    bigint_t *b = bn_new();

    if (!b) return NULL;
    size_t chunks = (bits + CHUNK_BITS - 1) / CHUNK_BITS;
    if (chunks == 0) chunks = 1;

    b->chunks = (chunk_t *)malloc(chunks * sizeof(chunk_t));
    if (!b->chunks) {
        free(b);
        return NULL;
    }

    b->chunks[0] = 0;
    b->cap = chunks;
    b->sign = 0;
    b->len = 1;
    return b;
}

void bn_memzero(void *p, size_t nbytes) {
#if defined(__GLIBC__) && defined(HAVE_EXPLICIT_BZERO)
    explicit_bzero(p, nbytes)
#else
    volatile unsigned char *q = (volatile unsigned char *)p;
    while (nbytes--) *q++ = 0;
#endif
}

void bn_free(bigint_t *b) {
    if (!b) return;
    if (b->chunks) {
        bn_memzero(b->chunks, b->cap * sizeof(chunk_t));
        free(b->chunks);
    }
    bn_memzero(b, sizeof(bigint_t));
    free(b);
}

int bn_wipe_free(bigint_t *a) {
    if (!a) return BN_OK;
    bn_free(a);
    return BN_OK;
}

int bn_normalize(bigint_t *a) {
    if (a == NULL) return BN_ERR_INVALID;
    while (a->len > 1 && a->chunks[a->len - 1] == 0) a->len--;
    if (a->len == 1 && a->chunks[0] == 0) a->sign = 0;
    return BN_OK;
}

static int bn_ensure_capacity(bigint_t *b, size_t required_cap) {
    if (b == NULL) return BN_ERR_INVALID;
    if (b->cap >= required_cap) return BN_OK;
    size_t new_cap = b->cap * 2;
    if (new_cap < required_cap) new_cap = required_cap;

    chunk_t *new_chunks = (chunk_t *)realloc(b->chunks, new_cap * sizeof(chunk_t));
    if (new_chunks == NULL) return BN_ERR_OOM;

    b->chunks = new_chunks;
    b->cap = new_cap;
    return BN_OK;
}

int bn_copy(const bigint_t *src, bigint_t *dst) {
    if (!src || !dst) return BN_ERR_INVALID;
    if (src == dst) return BN_OK;

    int status = bn_ensure_capacity(dst, src->len);
    if (status != BN_OK) return status;

    memcpy(dst->chunks, src->chunks, src->len * sizeof(chunk_t));

    dst->len = src->len;
    dst->sign = src->sign;

    return BN_OK;
}

int bn_cmp(const bigint_t *a, const bigint_t *b, int *result) {
    if (a == NULL || b == NULL || result == NULL) {
        return BN_ERR_INVALID;
    }

    if (a->sign != b->sign) {
        *result = (a->sign == 0) ? 1 : -1;
        return BN_OK;
    }

    // Compare lengths (magnitude).
    if (a->len != b->len) {
        *result = (a->len > b->len) ? 1 : -1;
        if (a->sign == 1) { // If both are negative
            *result *= -1;  // Flip the comparison result
        }
        return BN_OK;
    }

    // Signs and lengths are the same. Compare limbs from most to least significant.
    size_t i = a->len;
    while (i > 0) {
        i--;
        if (a->chunks[i] != b->chunks[i]) {
            *result = (a->chunks[i] > b->chunks[i]) ? 1 : -1;
            if (a->sign == 1) { // If both are negative
                *result *= -1;  // Flip the comparison result
            }
            return BN_OK;
        }
    }

    *result = 0;
    return BN_OK;
}

int bn_is_zero(const bigint_t *a, int *result) {
    if (a == NULL || result == NULL) {
        return BN_ERR_INVALID;
    }

    if (a->sign != 0) {
        *result = 0;
        return BN_OK;
    }

    for (size_t i = 0; i < a->len; i++) {
        if (a->chunks[i] != 0) {
            *result = 0;
            return BN_OK;
        }
    }

    *result = 1;
    return BN_OK;
}

int bn_uadd_internal(const bigint_t *a, const bigint_t *b, bigint_t *dst) {
    // We suppouse that there are not nulls
    const bigint_t *longer;
    const bigint_t *shorter;

    longer = (a->len >= b->len) ? a : b;
    shorter = (longer == a) ? b : a;

    int status = bn_ensure_capacity(dst, longer->len + 1);
    if (status != BN_OK) return status;

    size_t i = 0;
    chunk_t carry = 0;

    // Add chunks
    for (; i < shorter->len; i++) {
        dbl_chunk_t sum = (dbl_chunk_t)longer->chunks[i] + shorter->chunks[i] + carry;
        carry = sum >> CHUNK_BITS;
        dst->chunks[i] = (chunk_t)sum;
    }

    // Propagate the carry throught the remaining chunks (longer number)
    for (; i < longer->len; i++) {
        dbl_chunk_t sum = (dbl_chunk_t)longer->chunks[i] + carry;
        dst->chunks[i] = (chunk_t)sum;
        carry = sum >> CHUNK_BITS;
    }

    // Final carry
    if (carry > 0) {
        dst->chunks[i] = carry;
        dst->len = i + 1;
    } else {
        dst->len = longer->len;
    }

    bn_normalize(dst);
    return BN_OK;
}

int bn_usub_internal(const bigint_t *a, const bigint_t *b, bigint_t *dst) {
    int status = bn_ensure_capacity(dst, a->len);
    if (status != BN_OK) return status;

    size_t i = 0;
    chunk_t borrow = 0;

    // Subtract from chunks that both have
    for (; i < b->len; i++) {
        dbl_chunk_t diff = (dbl_chunk_t)a->chunks[i] - b->chunks[i] - borrow;
        dst->chunks[i] = (chunk_t)diff;
        borrow = (diff >> CHUNK_BITS) != 0;
    }

    // Propagete the borrow through the rest `a`
    for (; i < a->len; i++) {
        dbl_chunk_t diff = (dbl_chunk_t)a->chunks[i] - borrow;
        dst->chunks[i] = (chunk_t)diff;
        borrow = (diff >> CHUNK_BITS) != 0;
    }

    // We did assume (a >= b) <--> final borrow == 0
    assert(borrow == 0);

    dst->len = a->len;
    bn_normalize(dst);
    return BN_OK;
}

int bn_add(const bigint_t *a, const bigint_t *b, bigint_t *dst) {
    assert(a != dst && b != dst);
    if (a == NULL || b == NULL || dst == NULL) {
        return BN_ERR_INVALID;
    }

    int status;
    if (a->sign == b->sign) {
        // {(+a) + (+b)} or {(-a) + (-b)}
        status = bn_uadd_internal(a, b, dst);
        if (status != BN_OK) return status;
        dst->sign = a->sign;

    } else {
        // {(+a) - (-b)} or {(-a) + (+b)}
        int cmp_res;
        status = bn_cmp(a, b, &cmp_res);
        if (status != BN_OK) return status;

        if (cmp_res >= 0) { // |a| >= |b|
            status = bn_usub_internal(a, b, dst);
            if (status != BN_OK) return status;
            dst->sign = a->sign;
        } else {                         // |b| > |a|
            bn_usub_internal(b, a, dst); // Swapped order
            dst->sign = b->sign;
        }
    }

    bn_normalize(dst);
    return BN_OK;
}

int bn_sub(const bigint_t *a, const bigint_t *b, bigint_t *dst) {
    assert(a != dst && b != dst);
    if (a == NULL || b == NULL || dst == NULL) {
        return BN_ERR_INVALID;
    }

    // Save in the stack
    bigint_t b_neg;
    b_neg.chunks = b->chunks;
    b_neg.len = b->len;
    b_neg.cap = b->cap;

    // Flip the sign of b, unless b is zero.
    // The canonical representation of zero must have a sign of 0.
    int is_zero_res;
    int status = bn_is_zero(b, &is_zero_res);
    if (status != BN_OK) return status;

    if (is_zero_res) {
        b_neg.sign = 0;
    } else {
        b_neg.sign = 1 - b->sign;
    }

    // Call the add function with a and the negated b.
    return bn_add(a, &b_neg, dst);
}
