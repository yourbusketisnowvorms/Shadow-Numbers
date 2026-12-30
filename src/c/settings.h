#pragma once

#include <pebble.h>

void load_settings(void);
void inbox_received_handler(DictionaryIterator *iter, void *context);
