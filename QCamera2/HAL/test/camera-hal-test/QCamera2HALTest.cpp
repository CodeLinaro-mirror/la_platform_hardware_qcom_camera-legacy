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
#define LOG_TAG "QCamera2HALTest"

#include <fcntl.h>
#include <sys/stat.h>
#include <binder/IMemory.h>
#include <binder/MemoryBase.h>
#include <binder/MemoryHeapBase.h>
#include <utils/RefBase.h>
#include <cutils/properties.h>
#include <hardware/hardware.h>
#include <dlfcn.h>
#include <camera/CameraParameters.h>
#include "QCamera2HALTest.h"
#include <gbm_priv.h>
#include <gbm.h>
#include <libstagefrighthw/QComOMXMetadata.h>

using namespace android;

#define DUMP_MASK_VIDEO    1
#define DUMP_MASK_SNAPSHOT 2

static hw_module_t * module;
struct hw_device_t hw_dev;
struct hw_device_t * hw_device = &hw_dev;
static void *libptr;
camera_memory_t * handle;

nsecs_t timestamp_pic = 0;
int recording_hint = 0;
int store_meta_data_in_buffer = 0;

int (*hal_get_number_of_cameras)();
int (*hal_camera_device_open)(const struct hw_module_t* module, const char* id,
    struct hw_device_t** device);
int (*hal_close_camera_device)(hw_device_t *);
int (*hal_start_preview)(struct camera_device *);
int (*hal_stop_preview)(struct camera_device *);
int (*hal_set_CallBacks)(struct camera_device *,
    camera_notify_callback notify_cb, camera_data_callback data_cb,
    camera_data_timestamp_callback data_cb_timestamp,
    camera_request_memory get_memory, void *user);
int (*hal_set_preview_window)(struct camera_device *,
    struct preview_stream_ops *window);
int (*hal_enable_msg_type)(struct camera_device *, int32_t msg_type);
int (*hal_disable_msg_type)(struct camera_device *, int32_t msg_type);
int (*hal_msg_type_enabled)(struct camera_device *, int32_t msg_type);
int (*hal_preview_enabled)(struct camera_device *);
int (*hal_store_meta_data_in_buffers)(struct camera_device *, int enable);
int (*hal_release_preview_frame)(struct camera_device *, const void *opaque);
int (*hal_release_snapshot_frame)(struct camera_device *, const void *opaque);
int (*hal_start_recording)(struct camera_device *);
int (*hal_stop_recording)(struct camera_device *);
int (*hal_recording_enabled)(struct camera_device *);
int (*hal_release_recording_frame)(struct camera_device *, const void *opaque);
int (*hal_auto_focus)(struct camera_device *);
int (*hal_cancel_auto_focus)(struct camera_device *);
int (*hal_take_picture)(struct camera_device *);
int (*hal_cancel_picture)(struct camera_device *);
int (*hal_set_parameters)(struct camera_device *, const char *parms);
char* (*hal_get_parameters)(struct camera_device *);
int (*hal_put_parameters)(struct camera_device *, char *);
int (*hal_send_command)(struct camera_device *, int32_t cmd, int32_t arg1,
    int32_t arg2);
int (*hal_release)(struct camera_device *);

void __notify_cb(int32_t msg_type, int32_t ext1, int32_t ext2, void *user);
void __data_cb(int32_t msg_type, const camera_memory_t *data,
    unsigned int index, camera_frame_metadata_t *metadata, void *user);
void __data_cb_timestamp(nsecs_t timestamp, int32_t msg_type,
    const camera_memory_t *data, unsigned index, void *user);
camera_memory_t* __get_memory(int fd, size_t buf_size, uint32_t num_bufs,
    void *user __attribute__((unused)));

void * mapfd(int fd, size_t size);

int HAL_init()
{
    char * lib_name = "/usr/lib/hw/libcamera.so";
    libptr = dlopen(lib_name, RTLD_NOW);
    if (!libptr) {
        ALOGE("%s: Error loading library: %s\n", __func__, lib_name);
        return -1;
    }
    *(void **)&(hal_get_number_of_cameras) = dlsym(libptr,
        "get_number_of_cameras");
    *(void **)&(hal_camera_device_open) = dlsym(libptr, "camera_device_open");
    *(void **)&(hal_close_camera_device) = dlsym(libptr, "close_camera_device");
    *(void **)&(hal_start_preview) = dlsym(libptr, "start_preview");
    *(void **)&(hal_stop_preview) = dlsym(libptr, "stop_preview");
    *(void **)&(hal_set_CallBacks) = dlsym(libptr, "set_CallBacks");
    *(void **)&(hal_set_preview_window) = dlsym(libptr, "set_preview_window");
    *(void **)&(hal_enable_msg_type) = dlsym(libptr, "enable_msg_type");
    *(void **)&(hal_disable_msg_type) = dlsym(libptr, "disable_msg_type");
    *(void **)&(hal_msg_type_enabled) = dlsym(libptr, "msg_type_enabled");
    *(void **)&(hal_preview_enabled) = dlsym(libptr, "preview_enabled");
    *(void **)&(hal_store_meta_data_in_buffers) = dlsym(libptr,
        "store_meta_data_in_buffers");
    *(void **)&(hal_release_preview_frame) = dlsym(libptr,"release_preview_frame");
    *(void **)&(hal_release_snapshot_frame) = dlsym(libptr,"release_snapshot_frame");
    *(void **)&(hal_start_recording) = dlsym(libptr, "start_recording");
    *(void **)&(hal_stop_recording) = dlsym(libptr, "stop_recording");
    *(void **)&(hal_recording_enabled) = dlsym(libptr, "recording_enabled");
    *(void **)&(hal_release_recording_frame) = dlsym(libptr,"release_recording_frame");
    *(void **)&(hal_auto_focus) = dlsym(libptr, "auto_focus");
    *(void **)&(hal_cancel_auto_focus) = dlsym(libptr, "cancel_auto_focus");
    *(void **)&(hal_take_picture) = dlsym(libptr, "take_picture");
    *(void **)&(hal_cancel_picture) = dlsym(libptr, "cancel_picture");
    *(void **)&(hal_set_parameters) = dlsym(libptr, "set_parameters");
    *(void **)&(hal_get_parameters) = dlsym(libptr, "get_parameters");
    *(void **)&(hal_put_parameters) = dlsym(libptr, "put_parameters");
    *(void **)&(hal_send_command) = dlsym(libptr, "send_command");
    *(void **)&(hal_release) = dlsym(libptr, "release");

    if (!hal_get_number_of_cameras || !hal_camera_device_open
        || !hal_close_camera_device || !hal_start_preview || !hal_stop_preview
        || !hal_set_CallBacks || !hal_set_preview_window || !hal_enable_msg_type
        || !hal_disable_msg_type || !hal_msg_type_enabled
        || !hal_preview_enabled || !hal_store_meta_data_in_buffers
        || !hal_release_preview_frame || !hal_release_snapshot_frame
        || !hal_start_recording || !hal_stop_recording || !hal_recording_enabled
        || !hal_release_recording_frame || !hal_auto_focus
        || !hal_cancel_auto_focus || !hal_take_picture || !hal_cancel_picture
        || !hal_set_parameters || !hal_get_parameters || !hal_put_parameters
        || !hal_send_command || !hal_release) {

        ALOGE("%s: Error loading symbols\n", __func__);
        return -1;
    }

    return 0;
}

int HAL_deinit()
{
    ALOGV("%s \n", __func__);
    if (libptr) {
        dlclose(libptr);
    }
    return 0;
}

int camera_device_open(int id)
{
    ALOGV("In %s \n", __func__);

    int rc = hw_get_module(CAMERA_HARDWARE_MODULE_ID, (const hw_module_t **)&module);
    if (rc < 0 || module == NULL) {
        ALOGE("Could not load camera HAL module rc %d module %p", rc, module);
        return -1;
    }

    char Id = '0' + id;
    ALOGV("%s:%d: camera id %c", __func__, __LINE__, Id);

    //rc = hal_camera_device_open(module, Id, &hw_device);
    rc = module->methods->open(module, &Id, &hw_device);
    if (rc < 0 || hw_device == NULL) {
        ALOGE("Could not open camera rc %d hw_device %p", rc, hw_device);
        return -1;
    }

    return 0;
}

int close_camera_device()
{
    ALOGV("In %sn", __func__);
    int ret = hw_device->close(hw_device);
    ALOGV("X %s ret = %d\n", __func__, ret);
    return 0;
}

int start_preview()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_start_preview((struct camera_device *)hw_device);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return 0;
}

int stop_preview()
{
    ALOGV("E %s \n", __func__);
    hal_stop_preview((camera_device *)hw_device);
    ALOGV("X %s \n", __func__);
    return 0;
}

int set_callbacks(int cam_id)
{
    ALOGV("E %s \n", __func__);
    int ret = hal_set_CallBacks((struct camera_device *)hw_device, __notify_cb,
        __data_cb, __data_cb_timestamp, __get_memory, (void *)cam_id);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int set_preview_window()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_set_preview_window((struct camera_device *)hw_device,
        /*struct preview_stream_ops *window*/NULL);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int enable_msg_type(int msg_type)
{
    ALOGV("E %s msg_type %d\n", __func__, msg_type);
    int ret = hal_enable_msg_type((struct camera_device *)hw_device, msg_type);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int disable_msg_type(int msg_type)
{
    ALOGV("E %s msg_type %d\n", __func__, msg_type);
    int ret = hal_disable_msg_type((struct camera_device *)hw_device, msg_type);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int msg_type_enabled(int msg_type)
{
    ALOGV("E %s msg_type %d\n", __func__, msg_type);
    int ret = hal_msg_type_enabled((struct camera_device *)hw_device, msg_type);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int preview_enabled()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_preview_enabled((struct camera_device *)hw_device);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int store_meta_data_in_buffers(int enable)
{
    ALOGV("E %s \n", __func__);
    int ret = hal_store_meta_data_in_buffers((struct camera_device *)hw_device,
        enable);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int release_preview_frame(const void *opaque)
{
    ALOGV("E %s \n", __func__);
    int ret = hal_release_preview_frame((struct camera_device *)hw_device,
        opaque);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int release_snapshot_frame(const void *opaque)
{
    ALOGV("E %s \n", __func__);
    int ret = hal_release_snapshot_frame((struct camera_device *)hw_device,
        opaque);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}


int start_recording()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_start_recording((struct camera_device *)hw_device);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int stop_recording()
{
    ALOGV("E %s \n", __func__);
    hal_stop_recording((struct camera_device *)hw_device);
    ALOGV("X %s \n", __func__);
    return 0;
}

int recording_enabled()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_recording_enabled((struct camera_device *)hw_device);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int release_recording_frame(const void *opaque)
{
    ALOGV("E %s \n", __func__);
    int ret = hal_release_recording_frame((struct camera_device *)hw_device,
        opaque);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int auto_focus()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_auto_focus((struct camera_device *)hw_device);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int cancel_auto_focus()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_cancel_auto_focus((struct camera_device *)hw_device);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int take_picture()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_take_picture((struct camera_device *)hw_device);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int cancel_picture()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_cancel_picture((struct camera_device *)hw_device);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int set_parameters(const char *parms)
{
    ALOGV("E %s \n", __func__);
    int ret = -1;

    if (parms) {
        ALOGV("%s \n", (parms + 0));
        ALOGV("%s \n", (parms + 1096));
        ALOGV("%s \n", (parms + 2192));
        ALOGV("%s \n", (parms + 3288));
        ALOGV("%s \n", (parms + 4384));
        ALOGV("%s \n", (parms + 5480));
        ALOGV("%s \n", (parms + 6576));

        ret = hal_set_parameters((struct camera_device *)hw_device, parms);
    }

    ALOGV("X %s ret = %d \n", __func__, ret);
    return ret;
}

char* get_parameters()
{
    char *parms = hal_get_parameters((struct camera_device *)hw_device);

    if (parms) {
        ALOGV("%s \n", (parms + 0));
        ALOGV("%s \n", (parms + 1096));
        ALOGV("%s \n", (parms + 2192));
        ALOGV("%s \n", (parms + 3288));
        ALOGV("%s \n", (parms + 4384));
        ALOGV("%s \n", (parms + 5480));
        ALOGV("%s \n", (parms + 6576));
    }

    return parms;
}

int put_parameters(char *parms)
{
    ALOGV("E %s \n", __func__);
    int ret = hal_put_parameters((struct camera_device *)hw_device, parms);
    ALOGV("X %s ret = %d \n", __func__, ret);
    return ret;
}

int send_command(int cmd, int arg1, int arg2)
{
    ALOGV("E %s \n", __func__);
    int ret = hal_send_command((struct camera_device *)hw_device, cmd, arg1, arg2);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

int release()
{
    ALOGV("E %s \n", __func__);
    int ret = hal_release((struct camera_device *)hw_device);
    ALOGV("X %s ret= %d\n", __func__, ret);
    return ret;
}

void dumpFrameToFile(nsecs_t timestamp, int32_t msg_type, void* base, unsigned int index, struct gbm_bo *bo )
{
    char name[50];
    int file_fd, i;
    int num_planes = 2;
    int len = bo->width* bo->height;
    int height = bo->height;
    void *data = NULL;
    int stride = 128*( (bo->width + 127)/128);
    ssize_t written_len = 0;
    if(base != NULL) {
        if(msg_type & CAMERA_MSG_VIDEO_FRAME){
            snprintf(name, sizeof(name), "/data/misc/camera/video_%04d_%llu.yuv" , index,timestamp);
        } else if(msg_type & CAMERA_MSG_PREVIEW_FRAME) {
            snprintf(name, sizeof(name), "/data/misc/camera/preview_%04d_%llu.yuv" , index,timestamp);
        }
        file_fd = open(name, O_RDWR | O_CREAT, 0777);
        if (file_fd <= 0) {
            ALOGE("%s: cannot open file %s \n", __func__, name);
            return;
        }
        for(uint32_t i = 0; i < num_planes; i++){
            uint32_t index = 0;
            if(i > 0) {
                index += len;
                height = height/2;
            }
            for (int j = 0; j < height; j++) {
                 data = (void *)((uint8_t *)base + index);
                 written_len += write(file_fd, data, (size_t)bo->width);
                 index += stride;
             }
         }

        ALOGE("saved filename %s, written_len=%d\n", name, written_len);
        close(file_fd);
    } else{
            ALOGE("base address is NULL");
    }
    return;
}

void dumpJpegToFile(void *data, size_t size)
{
    char buf[64];
    static int idx=0;
    memset(buf, 0, sizeof(buf));
    snprintf(buf, sizeof(buf), "/data/misc/camera/snapshot_%llu_%d.jpg", timestamp_pic,idx++);
    int file_fd = open(buf, O_RDWR | O_CREAT, 0777);
    if (file_fd >= 0) {
        ssize_t written_len = write(file_fd, data, size);
        fchmod(file_fd, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
        ALOGV("%s: written number of bytes %d\n", __func__, written_len);
        close(file_fd);
    } else {
        ALOGE("%s: Failed to open file for Image dump", __func__);
    }
}

/* Internal Helper Functions*/
void __notify_cb(int32_t msg_type, int32_t ext1, int32_t ext2, void *user)
{
    ALOGV("%s\n", __FUNCTION__);
    ALOGV("msg_type 0x%x, ext1 %d ext2 %d \n", msg_type, ext1, ext2);
}

void __data_cb(int32_t msg_type, const camera_memory_t *data,
    unsigned int index, camera_frame_metadata_t *metadata, void *user)
{
    int rc, dump_enable = 0;
    char value[PROPERTY_VALUE_MAX];
    property_get("persist.camera.dump.enable", value, "0");
    dump_enable = atoi(value);

    ALOGV("%s\n", __FUNCTION__);
    ALOGV("msg_type 0x%x, data %p, metadata %p index %d \n", msg_type,
        (unsigned int *)data, (unsigned int *)metadata, index);

    if (msg_type & CAMERA_MSG_PREVIEW_FRAME) {
        ALOGV("%s:%d: CAMERA_MSG_PREVIEW_FRAME recording_hint %d", __func__, __LINE__, recording_hint);
        if (recording_hint) {
            release_preview_frame(data->data);
        }
    }

    if (msg_type & CAMERA_MSG_RAW_IMAGE) {
        ALOGV("%s:%d: CAMERA_MSG_RAW_IMAGE", __func__, __LINE__);
    }

    if (msg_type & CAMERA_MSG_COMPRESSED_IMAGE) {
        ALOGV("%s:%d: CAMERA_MSG_COMPRESSED_IMAGE", __func__, __LINE__);
        if (dump_enable & DUMP_MASK_SNAPSHOT) {
            if(data != NULL){
                struct gbm_bo *bo =reinterpret_cast< struct gbm_bo *>(data->handle);
                if(bo != NULL) {
                    int fd = gbm_bo_get_fd(bo);
                    ALOGV("%s:%d:CAMERA_MSG_COMPRESSED_IMAGE fd = %d, size=%d,W=%d, H=%d, al_W=%d, al_H=%d, format=%d", __func__,
                        __LINE__, fd, bo->size, bo->width, bo->height, bo->aligned_width, bo->aligned_height, bo->format);
                    void* base = (uint8_t*)mmap(0, data->size, PROT_READ | PROT_WRITE, MAP_SHARED, fd,0);
                    dumpJpegToFile(base, data->size);
                    rc = munmap(base, data->size);
                    release_snapshot_frame(data);
                    if(rc)
                        ALOGE("%s:%d: munmap failed rc=%d", __func__, __LINE__, rc);
                } else
                    ALOGE("%s:%d: bo is null", __func__, __LINE__);
            } else
                ALOGE("%s:%d: data is null", __func__, __LINE__);
        }
    }

    if (msg_type & CAMERA_MSG_POSTVIEW_FRAME) {
        ALOGV("%s:%d: CAMERA_MSG_POSTVIEW_FRAME", __func__, __LINE__);
    }

    if (msg_type & CAMERA_MSG_VIDEO_FRAME) {
        ALOGV("%s:%d: CAMERA_MSG_VIDEO_FRAME", __func__, __LINE__);
        release_recording_frame(data->data);
    }
}

void __data_cb_timestamp(nsecs_t timestamp, int32_t msg_type,
    const camera_memory_t *data, unsigned int index, void *user)
{
    char value[PROPERTY_VALUE_MAX];
    int dump_enable = 0;
    ALOGV("%s:timestamp %ld msg_type 0x%x, data %p, index %d \n", __func__, (long)timestamp,
        msg_type, (unsigned int *)data, index);

    timestamp_pic = timestamp;
    property_get("persist.camera.dump.enable", value, "0");
    dump_enable = atoi(value);

    if (msg_type & CAMERA_MSG_PREVIEW_FRAME) {
        ALOGV("%s:%d:CAMERA_MSG_PREVIEW_FRAME recording_hint %d, store_meta_data_in_buffer %d",
            __func__, __LINE__, recording_hint, store_meta_data_in_buffer);
        if (recording_hint || store_meta_data_in_buffer) {
            if (dump_enable & DUMP_MASK_VIDEO) {
                encoder_media_buffer_type *packet =reinterpret_cast< encoder_media_buffer_type *>(data->data);
                struct gbm_bo *bo =packet->meta_handle;
                int fd = gbm_bo_get_fd(bo);
                ALOGV("%s:%d:CAMERA_MSG_PREVIEW_FRAME fd = %d, size=%d,W=%d, H=%d, al_W=%d, al_H=%d, format=%d", __func__,
                    __LINE__, fd, bo->size, bo->width, bo->height, bo->aligned_width, bo->aligned_height, bo->format);
                void* base = (uint8_t*)mmap(0, bo->width*bo->aligned_height*3/2, PROT_READ | PROT_WRITE, MAP_SHARED, fd,0);
                dumpFrameToFile(timestamp, msg_type, base, index, bo);
                munmap(base, bo->width*bo->aligned_height*3/2);
            }
            release_preview_frame(data->data);
        }
    }

    if (msg_type & CAMERA_MSG_RAW_IMAGE) {
        ALOGV("%s:%d: CAMERA_MSG_RAW_IMAGE", __func__, __LINE__);
    }

    if (msg_type & CAMERA_MSG_POSTVIEW_FRAME) {
        ALOGV("%s:%d: CAMERA_MSG_POSTVIEW_FRAME", __func__, __LINE__);
    }

    if (msg_type & CAMERA_MSG_VIDEO_FRAME) {
        if (dump_enable  & DUMP_MASK_VIDEO) {
            encoder_media_buffer_type *packet =reinterpret_cast< encoder_media_buffer_type *>(data->data);
            struct gbm_bo *bo =packet->meta_handle;
            int fd = gbm_bo_get_fd(bo);
            ALOGV("%s:%d: CAMERA_MSG_VIDEO_FRAME fd = %d, size=%d,W=%d, H=%d, al_W=%d, al_H=%d, format=%d", __func__,
                __LINE__, fd, bo->size, bo->width, bo->height, bo->aligned_width, bo->aligned_height, bo->format);
            void* base = (uint8_t*)mmap(0, bo->width*bo->aligned_height*3/2, PROT_READ | PROT_WRITE, MAP_SHARED, fd,0);
            dumpFrameToFile(timestamp, msg_type, base, index, bo);
            munmap(base, bo->width*bo->aligned_height*3/2);
        }
        release_recording_frame(data->data);
    }
}

static void __put_memory(camera_memory_t *data)
{
    ALOGV("E %s data :%p \n", __FUNCTION__, (unsigned int *)data);
    if (!data)
        return;
    munmap(data->data, data->size);
    free(data);
    data = NULL;
    ALOGV("X %s\n", __FUNCTION__);
}

static void __put_memory_heap(camera_memory_t *data)
{

    ALOGV("E %s data :%p \n", __FUNCTION__, (unsigned int *)data);
    if (!data)
        return;
    free(data->data);
    free(data);
    data = NULL;
    ALOGV("X %s\n", __FUNCTION__);
}

camera_memory_t* __get_memory(int fd, size_t buf_size, uint32_t num_bufs,
    void *user __attribute__((unused)))
{
    ALOGV("%s fd:%d buffsize: %d num_bufs %d\n", __FUNCTION__, fd,
        (int)buf_size, num_bufs);

    handle = (camera_memory_t *)malloc(sizeof(camera_memory_t));

    if (fd == -1) {
        ALOGV("buffer size: %d\n", (int)(buf_size * num_bufs));
        handle->data = (void *)malloc(buf_size * num_bufs);
        handle->release = __put_memory_heap;
    } else {
        const size_t pagesize = getpagesize();
        ALOGV("pagesize: %d\n", (int)pagesize);
        buf_size = ((buf_size + pagesize - 1) & ~(pagesize - 1));
        ALOGV("new buf_size: %d caling mapfd\n", buf_size);
        handle->data = mapfd(fd, buf_size);
        ALOGV("after mapfd: %p\n", (int *)handle->data);
        handle->release = __put_memory;
    }

    handle->size = buf_size * num_bufs;
    handle->handle = NULL;
    ALOGV("%s handle :%p \n", __FUNCTION__, (unsigned int *)handle);

    return handle;
}

void * mapfd(int fd, size_t size)
{
    ALOGV("E %s fd %d size %d\n", __FUNCTION__, fd, (int)size);
    int offset = 0;
    void* base = NULL;
    if (size == 0) {
        // try to figure out the size automatically
#ifdef HAVE_ANDROID_OS
        // first try the PMEM ioctl
        ALOGV("first try the PMEM ioctl\n");
        pmem_region reg;
        int err = ioctl(fd, PMEM_GET_TOTAL_SIZE, &reg);
        if (err == 0)
        size = reg.len;
#endif
        if (size == 0) { // try fstat
            struct stat sb;
            if (fstat(fd, &sb) == 0)
                size = sb.st_size;
        }
        // if it didn't work, let mmap() fail.
    }
    ALOGV("calling mmap\n");
    base = (uint8_t*)mmap(0, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
        offset);
    if (base == MAP_FAILED) {
        ALOGV("mmap(fd=%d, size=%u) failed", fd, uint32_t(size));
        close(fd);
        return NULL;
    }
    ALOGV("mmap success base %p\n", (int *)base);
    return base;
}

int main(int argc, char *argv[])
{
    int rc = 0;
    int mode = 0;
    int camera_id = 0;

    bool use_case_single_preview = false;
    bool use_case_single_encoding = false;
    bool use_case_preview_and_encoding = false;
    bool use_case_dual_encoding = false;
    bool use_case_single_preview_snapshot = false;
    bool use_case_single_encoding_snapshot = false;
    bool use_case_dual_encoding_snapshot = false;

    printf("Usecase Menu:\n");
    printf("  1:Single stream preview\n");
    printf("  2:Single stream encoding\n");
    printf("  3:Two streams preview and encoding\n");
    printf("  4:Two stream encoding\n");
    printf("  5:Single Stream Preview and Snapshot\n");
    printf("  6:Single Stream Encoding and Snapshot\n");
    printf("  7:Dual Stream Encoding and Snapshot\n");
    printf("Select Usecase:");
    scanf("%d",&mode);

    if (mode == 1) {
        use_case_single_preview = true;
        printf("use_case_single_preview selected\n");
    } else if (mode == 2) {
        use_case_single_encoding = true;
        printf("use_case_single_encoding selected\n");
    } else if (mode == 3) {
        use_case_preview_and_encoding = true;
        printf("use_case_preview_and_encoding selected\n");
    } else if (mode == 4) {
        use_case_dual_encoding = true;
        printf("use_case_dual_encoding selected\n");
    } else if (mode == 5) {
        use_case_single_preview_snapshot = true;
        printf("use_case_single_preview_snapshot selected\n");
    } else if (mode == 6) {
        use_case_single_encoding_snapshot = true;
        printf("use_case_single_encoding_snapshot selected\n");
    } else if (mode == 7) {
        use_case_dual_encoding_snapshot = true;
        printf("use_case_dual_encoding_snapshot selected\n");
    } else {
        printf("ERROR: Invalid Entry!!!\n");
        return -1;
    }
    char value[PROPERTY_VALUE_MAX];
    property_get("persist.camera.id", value, "0");
    camera_id = atoi(value);

    rc = HAL_init();
    if (rc) {
        ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
        return -1;
    }

    int num_cam = hal_get_number_of_cameras();
    ALOGV("%s:%d: Number of cameras: %d", __func__, __LINE__, num_cam);

    if (num_cam <= camera_id) {
        ALOGE("%s:%d: failed: num_cam: %d camera_id %d", __func__, __LINE__,
            num_cam, camera_id);
        return -1;
    }


    rc = camera_device_open(camera_id);
    if (rc) {
        ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
        return -1;
    }

    set_callbacks(camera_id);

    android::CameraParameters camera_paramters;
    camera_paramters.unflatten(android::String8(get_parameters()));
    ALOGV("%s:%d: Supported preview sizes: %s ", __func__, __LINE__, camera_paramters.get("preview-size-values"));
    ALOGV("%s:%d: Supported video   sizes: %s ", __func__, __LINE__, camera_paramters.get("video-size-values"));
    ALOGV("%s:%d: Supported capture   sizes: %s ", __func__, __LINE__, camera_paramters.get("picture-size-values"));
    camera_paramters.set("low-power-mode", "enable");
    camera_paramters.set("no-display-mode", "1");
    camera_paramters.set("preview-size", "640x480");
    camera_paramters.set("video-size", "640x480");
    camera_paramters.set("picture-size", "640x480");
    camera_paramters.set("recording-hint", "false");
    camera_paramters.set("store-meta-data-in-buffers", "false");
    if (use_case_dual_encoding ||
        use_case_dual_encoding_snapshot) {

      camera_paramters.set("recording-hint", "true");
      camera_paramters.set("store-meta-data-in-buffers", "true");
      store_meta_data_in_buffers(1);
      printf("recording-hint [TRUE]\n");
      printf("store-meta-data-in-buffers [TRUE]\n");
    } else if (use_case_single_encoding){
      camera_paramters.set("store-meta-data-in-buffers", "true");
      store_meta_data_in_buffers(1);
      printf("store-meta-data-in-buffers [TRUE]\n");
      printf("recording-hint [FALSE]\n");
      store_meta_data_in_buffer = 1;
    } else if (use_case_single_encoding_snapshot){
      camera_paramters.set("zsl", "on");
      camera_paramters.set("store-meta-data-in-buffers", "true");
      store_meta_data_in_buffers(1);
      printf("store-meta-data-in-buffers [TRUE]\n");
      printf("recording-hint [FALSE]\n");
      store_meta_data_in_buffer = 1;
    } else {
        printf("recording-hint [FALSE]\n");
        printf("store-meta-data-in-buffers [FALSE]\n");
    }

    ALOGV("%s:%d: recording-hint: %s ", __func__, __LINE__, camera_paramters.get("recording-hint"));
    ALOGV("%s:%d: store-meta-data-in-buffers: %s ", __func__, __LINE__, camera_paramters.get("store-meta-data-in-buffers"));
    if(!strncmp(camera_paramters.get("recording-hint"), "true", 4)) {
        recording_hint = 1;
    }
    ALOGV("%s:%d: recording-hint: %d ", __func__, __LINE__, recording_hint);
    set_parameters(camera_paramters.flatten().string());

    uint32_t msg_type =
        CAMERA_MSG_ERROR            | // notifyCallback
        CAMERA_MSG_SHUTTER          | // notifyCallback
        //CAMERA_MSG_FOCUS            | // notifyCallback
        //CAMERA_MSG_ZOOM             | // notifyCallback
        CAMERA_MSG_PREVIEW_FRAME    | // dataCallback
        CAMERA_MSG_VIDEO_FRAME      | // data_timestamp_callback
        CAMERA_MSG_POSTVIEW_FRAME   | // dataCallback
        CAMERA_MSG_RAW_IMAGE        | // dataCallback
        CAMERA_MSG_COMPRESSED_IMAGE | // dataCallback
        CAMERA_MSG_RAW_IMAGE_NOTIFY | // dataCallback
        CAMERA_MSG_PREVIEW_METADATA | // dataCallback
        //CAMERA_MSG_FOCUS_MOVE       | // notifyCallback
        //CAMERA_MSG_STATS_DATA       |
        CAMERA_MSG_META_DATA        |
        CAMERA_MSG_ERROR;

    enable_msg_type(msg_type);


    if (use_case_single_preview) {

        printf("Single stream preview \n");

        printf("start_preview \n");
        rc = start_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }

        sleep(5);

        printf("stop_preview\n");
        rc = stop_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }

    }

    else if (use_case_single_encoding_snapshot) {


        printf("start_preview \n");
        rc = start_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(10);

        printf("Take snapshot\n");
        rc = take_picture();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(10);

        printf("stop_preview\n");
        rc = stop_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }

    }

    else if (use_case_dual_encoding_snapshot) {


        printf("start_preview \n");
        rc = start_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("start_recording\n");
        rc = start_recording();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("Take snapshot\n");
        rc = take_picture();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("stop_recording\n");
        rc = stop_recording();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("stop_preview\n");
        rc = stop_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }

    }

    else if (use_case_single_preview_snapshot) {

        printf("Snapshot \n");

        printf("start_preview \n");
        rc = start_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("Take snapshot\n");
        rc = take_picture();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("stop_preview\n");
        rc = stop_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }

    }

    else if (use_case_single_encoding) {

       printf("Single stream stream encoding \n");

       printf("start_preview \n");
        rc = start_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("stop_preview\n");
        rc = stop_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }

    }

    else if (use_case_preview_and_encoding) {

       printf("two streams preview and encoding \n");

       printf("start_preview \n");
        rc = start_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("start_recording\n");
        rc = start_recording();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("stop_recording\n");
        rc = stop_recording();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("stop_preview\n");
        rc = stop_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }

    }
    else {

       printf("two streams encoding\n");

       printf("start_preview \n");
        rc = start_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("start_recording\n");
        rc = start_recording();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("stop_recording\n");
        rc = stop_recording();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
        sleep(5);

        printf("stop_preview\n");
        rc = stop_preview();
        if (rc) {
            ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
            return -1;
        }
    }

    rc = close_camera_device();
    if (rc) {
        ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
        return -1;
    }

    rc = HAL_deinit();
    if (rc) {
        ALOGE("%s:%d: failed: %d ", __func__, __LINE__, rc);
        return -1;
    }

    return 0;
}
