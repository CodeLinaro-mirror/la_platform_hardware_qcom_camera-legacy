/* Copyright (c) 2019, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 *       copyright notice, this list of conditions and the following
 *       disclaimer in the documentation and/or other materials provided
 *       with the distribution.
 *     * Neither the name of The Linux Foundation nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

#ifndef QCAMERA2_HAL_TEST_H
#define QCAMERA2_HAL_TEST_H

#include "camera.h"
#include <utils/Timers.h>

#ifdef HAVE_ANDROID_OS
#include <linux/android_pmem.h>
#endif
#else
#include "QualcommCamera.h"
#endif
  int HAL_init();

  int HAL_deinit();

  int camera_device_open(int id);

  int close_camera_device();

  int start_preview();

  int stop_preview();

  int set_callbacks(int cam_id);

  int set_preview_window();

  int enable_msg_type(int msg_type);

  int disable_msg_type(int msg_type);

  int msg_type_enabled(int msg_type);

  int preview_enabled();

  int store_meta_data_in_buffers(int enable);

  int start_recording();

  int stop_recording();

  int recording_enabled();

  int release_recording_frame(const void *opaque);

  int auto_focus();

  int cancel_auto_focus();

  int take_picture();

  int cancel_picture();

  int set_parameters(const char *parms, int use_default);

  char* get_parameters();

  int put_parameters(char *);

  int send_command(int cmd, int arg1, int arg2);

  int release();

