#include "cvt.h"

// Converting to textures for backend
#include <EGL/egl.h>
#include <stdio.h>

#include "server-way.h"

typedef void (*PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)(GLenum target, GLeglImageOES);

static PFNGLEGLIMAGETARGETTEXTURE2DOESPROC p_glEGLImageTargetTexture2DOES = NULL;
static PFNEGLCREATEIMAGEKHRPROC p_eglCreateImageKHR = NULL;
static PFNEGLDESTROYIMAGEKHRPROC p_eglDestroyImageKHR = NULL;

void load_glext_funcs(void) {
    printf("Beginning to load special opengl ext functions\n");

    p_glEGLImageTargetTexture2DOES = (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)
        eglGetProcAddress("glEGLImageTargetTexture2DOES");

    p_eglCreateImageKHR = (PFNEGLCREATEIMAGEKHRPROC)
        eglGetProcAddress("eglCreateImageKHR");

    p_eglDestroyImageKHR = (PFNEGLDESTROYIMAGEKHRPROC)
        eglGetProcAddress("eglDestroyImageKHR");

    printf("Finishing to load special opengl ext functions\n");
}


static int32_t cvt_dmabuf_to_texture(EGLDisplay egl_display, 
        struct ServerDMABuf *buf, struct Tex *tex) {
    EGLint attribs[64];
    size_t i = 0;
    // General
    attribs[i++] = EGL_WIDTH;
    attribs[i++] = buf->width;
    attribs[i++] = EGL_HEIGHT;
    attribs[i++] = buf->height;
    attribs[i++] = EGL_LINUX_DRM_FOURCC_EXT;
    attribs[i++] = buf->format;

    // Plane 0
    attribs[i++] = EGL_DMA_BUF_PLANE0_FD_EXT;
    attribs[i++] = buf->params.fd;
    attribs[i++] = EGL_DMA_BUF_PLANE0_OFFSET_EXT;
    attribs[i++] = buf->params.offset;
    attribs[i++] = EGL_DMA_BUF_PLANE0_PITCH_EXT;
    attribs[i++] = buf->params.stride;

    if (buf->params.modifier != DRM_FORMAT_MOD_INVALID) {
        attribs[i++] = EGL_DMA_BUF_PLANE0_MODIFIER_LO_EXT;
        attribs[i++] = (uint32_t)(buf->params.modifier & 0xFFFFFFFF);
        attribs[i++] = EGL_DMA_BUF_PLANE0_MODIFIER_HI_EXT;
        attribs[i++] = (uint32_t)(buf->params.modifier >> 32);
    }
    attribs[i++] = EGL_NONE;

    // Do the import
    assert(p_eglCreateImageKHR);
    printf("creating image\n");
    tex->image = p_eglCreateImageKHR(egl_display, EGL_NO_CONTEXT, 
            EGL_LINUX_DMA_BUF_EXT, (EGLClientBuffer)NULL, attribs);
    if (tex->image == EGL_NO_IMAGE) {
        printf("We failed to convert a dmabuf to a gl image err=0x%x, w=%d, h=%d, fmt=0x%x, fd=%d, off=%u, stride=%u, mod=0x%lx\n",
                eglGetError(), buf->width, buf->height, buf->format,
                buf->params.fd, buf->params.offset, buf->params.stride);
        return -1;
    }

    // Create a texture and connect it to the image
    printf("creating texture from image\n");
    glGenTextures(1, &tex->texture);
    glBindTexture(GL_TEXTURE_2D, tex->texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    p_glEGLImageTargetTexture2DOES(GL_TEXTURE_2D, tex->image);
    glBindTexture(GL_TEXTURE_2D, 0);

    tex->egl_display = egl_display;

    return 0;
}

int32_t get_tex(struct ServerState *server, EGLDisplay egl_display,
        struct Tex *tex) {
    struct ServerSurface *surface = server->one_client_surface;
    if (!surface) return -1; 
    printf("I got a surface from my one client! %p\n", surface->active_buffer);

    struct wl_resource *committed_buffer = surface->active_buffer;
    if (!committed_buffer) return -1;
    printf("My one client had a buffer! %p\n", committed_buffer);

    struct ServerDMABuf *buf = wl_resource_get_user_data(committed_buffer);
    if (!buf) return -1;
    printf("I got my private dmabuf from the committed wayland buffer!\n");

    printf("Beginning the conversion\n");
    cvt_dmabuf_to_texture(egl_display, buf, tex);

    return 0;
}
void tex_destroy(struct Tex *tex) {
    p_eglDestroyImageKHR(tex->egl_display, tex->image);
    glDeleteTextures(1, &tex->texture);
}
