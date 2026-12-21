/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Copyright (C) 2017 The Android Open Source Project
 */

#ifndef __ANDROID_AB_MANAGE_H
#define __ANDROID_AB_MANAGE_H



int safety_abc_setup(int mark_type, int slot);

int android_ab_manage(int rom_slot);

#endif /* __ANDROID_AB_MANAGE_H */
