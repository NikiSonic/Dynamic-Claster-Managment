//расширения

#include <stdio.h>
#include <string.h>

#include "ext.h"

static char key[64];    // пустой = без шифрования

void ext_set_key(const char *k)
{
    snprintf(key, sizeof key, "%s", k);
}

// xor текста с ключом, второй раз тем же ключом = обратно
static void xor_text(struct msg *m)
{
    int klen = strlen(key);
    for (int i = 0; i < TEXT_SIZE && m->text[i] != 0; i++) {
        char k = key[i % klen];
        if (m->text[i] != k)        // одинаковые дали бы 0, а 0 = конец строки
            m->text[i] ^= k;
    }
}

void ext_encode(struct msg *m)
{
    // шифруем текст, если есть ключ
    if (key[0] != 0 && m->type == MSG_DATA) {
        xor_text(m);
        m->flags |= FLAG_XOR;       // пометить: текст зашифрован
    }
}

void ext_decode(struct msg *m)
{
    // расшифровываем, если помечено и есть ключ
    if ((m->flags & FLAG_XOR) && key[0] != 0)
        xor_text(m);
}
