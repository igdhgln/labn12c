#include "search.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define RK_BASE UINT64_C(256)
#define RK_MOD  UINT64_C(1000000007)

/* TODO 1: Polynomial hash-ийг Horner-ийн аргаар O(length) хугацаанд бод.
- Дараагийн байтыг нэмэх бүрдээ RK_MOD модуль авна.
 */
uint64_t rk_hash(const unsigned char *data, size_t length)
{
    if (data == NULL || length == 0) {
        return 0;
    }

    uint64_t h = 0;
    for (size_t i = 0; i < length; ++i) {
        h = (h * RK_BASE + (uint64_t)data[i]) % RK_MOD;
    }
    return h;
}

/* TODO 2: Цонхны hash-ийг O(1) хугацаанд шинэчил.
- Хуучин эхний байтын high_power-тэй гишүүнийг хасаад, нэг зэргээр
- шилжүүлэн шинэ байтыг нэмнэ. Модультай хасалт сөрөг болж болохыг
- анхаар; unsigned хальж буурсан утга нь зөв модуль гэсэн үг биш.
 */
uint64_t rk_roll(uint64_t current, unsigned char outgoing,
                 unsigned char incoming, uint64_t high_power)
{
    uint64_t cur = current % RK_MOD;
    uint64_t hp = high_power % RK_MOD;
    uint64_t out_term = (((uint64_t)outgoing % RK_MOD) * hp) % RK_MOD;

    /* cur < out_term үед unsigned underflow гарахаас сэргийлнэ */
    uint64_t rem = (cur + RK_MOD - out_term) % RK_MOD;
    return (rem * RK_BASE + ((uint64_t)incoming % RK_MOD)) % RK_MOD;
}

static uint64_t rk_pow_mod(uint64_t base, size_t exp, uint64_t mod)
{
    uint64_t result = 1 % mod;
    uint64_t b = base % mod;
    while (exp > 0) {
        if ((exp & 1u) != 0u) {
            result = (result * b) % mod;
        }
        b = (b * b) % mod;
        exp >>= 1;
    }
    return result;
}

/* TODO 3: Rolling hash-аар бүх олдцыг хай.
 *
- - search.h дахь оролт болон буцаах утгын гэрээг мөрдөнө.
- - Pattern ба эхний цонхны hash, high_power-ийг нэг удаа тооцно.
- - Hash таарсан бүрт байт бүрээр баталгаажуулна (memcmp зөвшөөрнө).
-   Hash тэнцүү байлаа ч өөр текст байж болно.
- - Жинхэнэ match бүрт emit(start, context) дуудна.
- - Цонхыг нэг байтаар шилжүүлж, давхцсан match-үүдийг ч олно.
 *
- Hash тооцоолол ба шилжилт O(n+m). Байт бүрээр баталгаажуулах
- нэмэлт хугацаа O(H*m), H = hash тэнцсэн цонхны тоо.
- Нийт хамгийн муу хугацаа O(n*m); тогтмол модуль хэрэглэж байгаа
- учраас дурын оролтод шугаман хугацаа гэж батлахгүй.
- Нэмэлт санах ой O(1). Emit-ийн өөрийн ажлыг хугацаанд оруулаагүй.
- main() аль хэдийн -i сонголтын нормчлолыг хийсэн байна.
 */
int search_all(const unsigned char *text, size_t n,
               const unsigned char *pattern, size_t m,
               match_fn emit, void *context)
{
    if (m == 0 || pattern == NULL || emit == NULL || (n > 0 && text == NULL)) {
        return SEARCH_BAD_ARGUMENT;
    }

    if (n == 0 || m > n) {
        return SEARCH_OK;
    }

    const uint64_t pattern_hash = rk_hash(pattern, m);
    uint64_t window_hash = rk_hash(text, m);
    const uint64_t high_power = rk_pow_mod(RK_BASE, m - 1, RK_MOD);

    const size_t last_start = n - m;

    for (size_t i = 0; i <= last_start; ++i) {
        if (window_hash == pattern_hash) {
            if (memcmp(text + i, pattern, m) == 0) {
                int status = emit(i, context);
                if (status != 0) {
                    return SEARCH_OUTPUT_ERROR;
                }
            }
        }

        if (i < last_start) {
            window_hash = rk_roll(window_hash, text[i], text[i + m], high_power);
        }
    }

    return SEARCH_OK;
}
