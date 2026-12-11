//расширения

#ifndef EXT_H
#define EXT_H

#include "proto.h"

void ext_set_key(const char *key);  // ключ для xor
void ext_encode(struct msg *m);     // перед отправкой
void ext_decode(struct msg *m);     // после приёма

#endif
