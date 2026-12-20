#include "compat/include/console_video_buffer.h"
#include <limits.h>
#include <string.h>

void frontend_video_abort_pending(frontend_video *video)
{
    if (!video) return;
    if (video->pending) HeapFree(GetProcessHeap(), 0, video->pending);
    video->pending = NULL;
    video->pending_serial = video->received = 0;
    video->pending_validated = FALSE;
    ZeroMemory(&video->pending_description, sizeof(video->pending_description));
}

void frontend_video_dispose(frontend_video *video)
{
    if (!video) return;
    frontend_video_abort_pending(video);
    if (video->pixels) HeapFree(GetProcessHeap(), 0, video->pixels);
    ZeroMemory(video, sizeof(*video));
}

DWORD frontend_video_begin(frontend_video *video, uint32_t serial,
    const console_video_description *description)
{
    uint32_t stride, bytes;
    BYTE *pending;
    unsigned int i;
    if (!video || !description) return ERROR_INVALID_PARAMETER;
    if (serial <= video->serial) return ERROR_INVALID_DATA;
    if (description->kind!=CONSOLE_VIDEO_TEXT_CONFIGURATION &&
        (!description->width || !description->height ||
        description->width > SHRT_MAX || description->height > SHRT_MAX))
        return ERROR_INVALID_DATA;
    /* SHRT_MAX dimensions and 8-bit DIBs cap the largest padded row at 32768. */
    if(description->kind==CONSOLE_VIDEO_TEXT_FRAME) {
        if(description->depth || description->width>160 || description->height>96)
            return ERROR_INVALID_DATA;
        stride=description->stride;
        if(stride!=description->width*2 &&
            stride!=description->width*3)return ERROR_INVALID_DATA;
        bytes=sizeof(console_text_style)+stride*description->height;
    } else if(description->kind==CONSOLE_VIDEO_TEXT_CONFIGURATION) {
        if(description->width || description->height || description->stride || description->depth)
            return ERROR_INVALID_DATA;
        stride=0;bytes=sizeof(console_text_style);
    } else if(description->kind==CONSOLE_VIDEO_DIB) {
        if(description->depth!=1 && description->depth!=8)return ERROR_INVALID_DATA;
        stride = ((description->width * description->depth + 31) / 32) * 4;
        bytes = stride * description->height;
    } else return ERROR_INVALID_DATA;
    if (stride != description->stride || bytes != description->bytes)
        return ERROR_INVALID_DATA;
    for (i = 0; i < 256; ++i)
        if (description->palette[i] & 0xff000000u) return ERROR_INVALID_DATA;
    pending = HeapAlloc(GetProcessHeap(), 0, (SIZE_T)bytes);
    if (!pending) return ERROR_NOT_ENOUGH_MEMORY;
    frontend_video_abort_pending(video);
    video->pending = pending;
    video->pending_description = *description;
    video->serial = video->pending_serial = serial;
    return ERROR_SUCCESS;
}

static BOOL valid_text(const console_video_description *frame, const BYTE *data)
{
    const console_text_style *style=(const console_text_style *)data;
    if (frame->kind==CONSOLE_VIDEO_TEXT_FRAME && frame->stride==frame->width*3) {
        const BYTE *cells=data+sizeof(*style);
        uint32_t i,count=frame->width*frame->height;
        for(i=0;i<count;++i)
            if(cells[i*3+2]&~CONSOLE_TEXT_STYLE_MASK) return FALSE;
    }
    return style->font_height && style->font_height<=32 &&
        style->attribute_font_select<=1 && style->cursor_visible<=1 &&
        style->cursor_height>=0 && style->cursor_height<=32 &&
        style->cursor_height1>=0 && style->cursor_height1<=32 &&
        style->cursor_start>=-32 && style->cursor_start<=31 &&
        style->cursor_start1>=-32 && style->cursor_start1<=31;
}

DWORD frontend_video_stage_data(frontend_video *video, uint32_t serial,
    uint32_t offset, const void *data, uint32_t bytes)
{
    if (!video || !data) return ERROR_INVALID_PARAMETER;
    if (!video->pending || serial != video->pending_serial ||
        offset != video->received || !bytes ||
        bytes > video->pending_description.bytes - video->received) {
        frontend_video_abort_pending(video);
        return ERROR_INVALID_DATA;
    }
    memcpy(video->pending + offset, data, bytes);
    video->received += bytes;
    if (video->received == video->pending_description.bytes) {
        if(video->pending_description.kind!=CONSOLE_VIDEO_DIB &&
            !valid_text(&video->pending_description,video->pending)) {
            frontend_video_abort_pending(video);
            return ERROR_INVALID_DATA;
        }
        video->pending_validated = TRUE;
    }
    return ERROR_SUCCESS;
}

/* Preview and commit use the same transition. Leave the displaced
 * allocation in pending so only the owner needs to dispose of it. */
static void apply_pending(frontend_video *video)
{
    if(video->pending_description.kind==CONSOLE_VIDEO_TEXT_CONFIGURATION) {
        memcpy(&video->configuration.style,video->pending,sizeof(console_text_style));
        memcpy(video->configuration.palette,video->pending_description.palette,
            sizeof(video->configuration.palette));
        video->configuration_serial=video->pending_serial;
    } else {
        BYTE *old=video->pixels;
        video->pixels=video->pending;
        video->pending=old;
        video->description=video->pending_description;
        video->published_serial=video->pending_serial;
    }
}

BOOL frontend_video_preview(const frontend_video *video,frontend_video *view)
{
    *view=*video;
    if(!view->pending_validated)return FALSE;
    apply_pending(view);
    view->pending=NULL;
    view->pending_validated=FALSE;
    return TRUE;
}

DWORD frontend_video_commit_pending(frontend_video *video)
{
    if(!video || !video->pending_validated)return ERROR_INVALID_STATE;
    apply_pending(video);
    frontend_video_abort_pending(video);
    return ERROR_SUCCESS;
}

DWORD frontend_video_data(frontend_video *video,uint32_t serial,
    uint32_t offset,const void *data,uint32_t bytes)
{
    DWORD error=frontend_video_stage_data(video,serial,offset,data,bytes);
    if(error)return error;
    return video->pending_validated ?
        frontend_video_commit_pending(video) : ERROR_SUCCESS;
}

DWORD frontend_video_text(frontend_video *video, uint32_t serial)
{
    if (!video) return ERROR_INVALID_PARAMETER;
    if (serial <= video->serial) return ERROR_INVALID_DATA;
    frontend_video_dispose(video);
    video->serial = video->published_serial = serial;
    return ERROR_SUCCESS;
}
