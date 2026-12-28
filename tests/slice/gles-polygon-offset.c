/* SGX535 and SGX543 encode signed five-bit polygon offsets at draw time.
 * The guest and its saved contexts retain the submitted values.
 *
 * SLICE:gpu include/hw/arm/guest-services/gles.h typedef GLESGuestGPU
 * SLICE:gpu hw/arm/gles-host.c range #ifndef GLES_HOST_ANGLE\nGLESGuestGPU gles_host_gpu; | #define gh (*gh_current)
 * SLICE hw/arm/gles-host.c fn gles_f gles_x gles_sgx_offset gles_polygon_offset
 * SLICE:set hw/arm/gles-host.c range case GLES_SLOT_POLYGON_OFFSET: | case GLES_SLOT_STENCIL_FUNC:
 * SLICE:set hw/arm/gles-host.c range case GLES_SLOT_POLYGON_OFFSETX: | case GLES_SLOT_ROTATEX:
 * SLICE:get hw/arm/gles-host.c range case GL_POLYGON_OFFSET_FACTOR: case GL_POLYGON_OFFSET_UNITS: { | case GL_PACK_ALIGNMENT:
 * SLICE:save hw/arm/gles-host-snapshot.c.inc range if (gles_sgx) { | glGetFloatv(GL_LINE_WIDTH,
 * SLICE:load hw/arm/gles-host-snapshot.c.inc range gles_polygon_offset(s->poly_factor, | glLineWidth(s->line_width);
 * PKG glib-2.0
 * CFLAGS -lm
 */
#include <assert.h>
#include <glib.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include "gpu.h"

typedef float GLfloat;
typedef int GLint;
enum { GLES_SLOT_POLYGON_OFFSET, GLES_SLOT_POLYGON_OFFSETX };
enum { GL_POLYGON_OFFSET_FACTOR, GL_POLYGON_OFFSET_UNITS };
static struct { GLfloat poly_factor, poly_units; } gh, saved, *s = &saved;
static GLfloat host[2];

static void glPolygonOffset(GLfloat factor, GLfloat units)
{
    host[0] = factor;
    host[1] = units;
}

static void glGetFloatv(unsigned pname, GLfloat *value)
{
    *value = host[pname];
}

#include "slice.h"
static int set(unsigned slot, uint32_t *a)
{
    switch (slot) {
#include "set.h"
    }
    return -1;
}

static float get(unsigned pname, bool floating, bool boolean)
{
    union { GLfloat f[1]; GLint i[1]; bool b[1]; } v;
    bool emulated = true;
    switch (pname) {
#include "get.h"
    }
    assert(!emulated);
    return floating ? v.f[0] : boolean ? v.b[0] : v.i[0];
forward:
    return host[pname];
}

int main(void)
{
    union { GLfloat f[2]; uint32_t u[2]; } input = { .f = { 0.125f, -32768.0f } };
    for (GLESGuestGPU gpu = GLES_GPU_SGX535; gpu <= GLES_GPU_SGX543; gpu++) {
        gles_host_set_gpu(gpu);
        assert(!set(GLES_SLOT_POLYGON_OFFSET, input.u));
        assert(host[0] == 1 && host[1] == -16);
        assert(get(GL_POLYGON_OFFSET_FACTOR, true, false) == 0.125f);
        assert(get(GL_POLYGON_OFFSET_UNITS, false, false) == -32768);
        assert(get(GL_POLYGON_OFFSET_FACTOR, false, true) == 1);
#include "save.h"
        uint32_t fixed[] = { (uint32_t)-0x14000, 16u << 16 };
        assert(!set(GLES_SLOT_POLYGON_OFFSETX, fixed));
        assert(host[0] == -2 && host[1] == 15);
        assert(get(GL_POLYGON_OFFSET_FACTOR, true, false) == -1.25f);
#include "load.h"
        assert(host[0] == 1 && host[1] == -16);
        assert(get(GL_POLYGON_OFFSET_UNITS, true, false) == -32768);
        gles_polygon_offset(0, 1);
        assert(host[0] == 0 && host[1] == 1);
        assert(!get(GL_POLYGON_OFFSET_FACTOR, false, true));
    }
    gles_host_set_gpu(GLES_GPU_MBX);
    assert(!set(GLES_SLOT_POLYGON_OFFSET, input.u));
    assert(host[0] == input.f[0] && host[1] == input.f[1]);
}
