/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Copyright (C) 2017 The Android Open Source Project
 */

#ifndef __ANDROID_CMD_H
#define __ANDROID_CMD_H

/* Android abc API */
int do_abc_load(void);
int do_abc_store(void);
int do_abc_dump(void);
int do_abc_get_number(void);
int do_abc_get_current(void);
int do_abc_get_suffix(int slot);
int do_abc_mark_successful(int slot);
int do_abc_mark_active(int slot);
int do_abc_mark_unbootable(int slot);
boolean abc_is_bootable(int slot);
boolean abc_is_successful(int slot);

/* Android bcb API */
int do_bcb_load(void);
int do_bcb_store(void);
int do_bcb_dump(const char *field_str);
int do_bcb_set(const char *field_str, const char *value_str);
int do_bcb_clear(const char *field_str);

#endif /* __ANDROID_CMD_H */
