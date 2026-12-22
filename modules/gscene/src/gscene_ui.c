#include "gscene.h"

#include <math.h>
#include <string.h>

static bool gsc_ui_finite(float v)
{
    return isfinite((double)v) != 0;
}

static bool gsc_ui_finite_vec3(GM_Vec3 v)
{
    return gsc_ui_finite(v.x) && gsc_ui_finite(v.y) && gsc_ui_finite(v.z);
}

static bool gsc_ui_valid_quad(const GSCUiQuad* quad)
{
    return quad && quad->segments >= 1 && quad->segments <= GSC_UI_QUAD_MAX_SEGMENTS &&
           gsc_ui_finite(quad->bounds.x) && gsc_ui_finite(quad->bounds.y) &&
           gsc_ui_finite(quad->bounds.w) && gsc_ui_finite(quad->bounds.h) &&
           quad->bounds.w > 0.0f && quad->bounds.h > 0.0f;
}

static uint32_t gsc_ui_index(const GSCUiQuad* quad, uint32_t col, uint32_t row)
{
    return row * (quad->segments + 1) + col;
}

GSCResult GSCUiQuadInit(GSCUiQuad* quad, GSCNodeId node, GSCRect bounds,
                        uint32_t segments)
{
    uint32_t col, row;
    if (!quad) return GSC_ERR_ARG;
    memset(quad, 0, sizeof *quad);
    if (node == GSC_INVALID_NODE || segments == 0 ||
        segments > GSC_UI_QUAD_MAX_SEGMENTS || !gsc_ui_finite(bounds.x) ||
        !gsc_ui_finite(bounds.y) || !gsc_ui_finite(bounds.w) ||
        !gsc_ui_finite(bounds.h) || bounds.w <= 0.0f || bounds.h <= 0.0f) {
        return GSC_ERR_ARG;
    }
    quad->node = node;
    quad->segments = segments;
    quad->bounds = bounds;
    for (row = 0; row <= segments; row++) {
        for (col = 0; col <= segments; col++) {
            uint32_t index = gsc_ui_index(quad, col, row);
            quad->vertices[index] = (GM_Vec3){
                bounds.x + bounds.w * (float)col / (float)segments,
                bounds.y + bounds.h * (float)row / (float)segments,
                0.0f
            };
        }
    }
    return GSC_OK;
}

GSCNodeId GSCUiQuadSpawn(GSCWorld* w, const GSCNodeDef* def, uint32_t segments,
                         GSCUiQuad* quad)
{
    GSCNodeId node;
    if (!w || !def || !quad) return GSC_INVALID_NODE;
    node = GSC_AddNode(w, def);
    if (node == GSC_INVALID_NODE) return GSC_INVALID_NODE;
    if (GSCUiQuadInit(quad, node, def->bounds, segments) != GSC_OK) {
        (void)GSC_DestroyNode(w, node);
        return GSC_INVALID_NODE;
    }
    return node;
}

GSCResult GSCUiQuadSetVertex(GSCUiQuad* quad, uint32_t col, uint32_t row,
                             GM_Vec3 position)
{
    if (!gsc_ui_valid_quad(quad) || col > quad->segments || row > quad->segments ||
        !gsc_ui_finite_vec3(position)) return GSC_ERR_ARG;
    quad->vertices[gsc_ui_index(quad, col, row)] = position;
    return GSC_OK;
}

GSCResult GSCUiQuadGetVertex(const GSCUiQuad* quad, uint32_t col, uint32_t row,
                             GM_Vec3* out)
{
    if (!gsc_ui_valid_quad(quad) || !out || col > quad->segments || row > quad->segments) {
        return GSC_ERR_ARG;
    }
    *out = quad->vertices[gsc_ui_index(quad, col, row)];
    return GSC_OK;
}

void GSCUiQuadReset(GSCUiQuad* quad)
{
    GSCRect bounds;
    uint32_t segments, node;
    if (!gsc_ui_valid_quad(quad)) return;
    bounds = quad->bounds;
    segments = quad->segments;
    node = quad->node;
    (void)GSCUiQuadInit(quad, node, bounds, segments);
}

uint32_t GSCUiQuadVertexCount(const GSCUiQuad* quad)
{
    uint32_t side;
    if (!gsc_ui_valid_quad(quad)) return 0;
    side = quad->segments + 1;
    return side * side;
}

uint32_t GSCUiQuadTriangleCount(const GSCUiQuad* quad)
{
    if (!gsc_ui_valid_quad(quad)) return 0;
    return quad->segments * quad->segments * 2;
}

GSCResult GSCUiQuadTriangle(const GSCUiQuad* quad, uint32_t triangle,
                            uint32_t indices[3])
{
    uint32_t cell, col, row, stride, a, b, c, d;
    if (!gsc_ui_valid_quad(quad) || !indices || triangle >= GSCUiQuadTriangleCount(quad)) {
        return GSC_ERR_ARG;
    }
    cell = triangle / 2;
    col = cell % quad->segments;
    row = cell / quad->segments;
    stride = quad->segments + 1;
    a = gsc_ui_index(quad, col, row);
    b = a + 1;
    c = a + stride;
    d = c + 1;
    if ((triangle & 1u) == 0) {
        indices[0] = a;
        indices[1] = b;
        indices[2] = c;
    } else {
        indices[0] = b;
        indices[1] = d;
        indices[2] = c;
    }
    return GSC_OK;
}

static bool gsc_ui_valid_camera(const GSCUiCamera* camera)
{
    GM_Vec3 forward;
    if (!camera || !gsc_ui_finite_vec3(camera->eye) ||
        !gsc_ui_finite_vec3(camera->target) || !gsc_ui_finite_vec3(camera->up) ||
        !gsc_ui_finite(camera->fov_and_deg) || !gsc_ui_finite(camera->aspect) ||
        !gsc_ui_finite(camera->near_z) || !gsc_ui_finite(camera->far_z) ||
        camera->fov_and_deg <= 0.0f || camera->fov_and_deg >= 179.0f ||
        camera->aspect <= 0.0f || camera->near_z <= 0.0f ||
        camera->far_z <= camera->near_z) return false;
    forward = GM_Vec3Sub(camera->target, camera->eye);
    if (GM_Vec3LenSq(forward) <= 1.0e-12f) return false;
    return GM_Vec3LenSq(GM_Vec3Cross(forward, camera->up)) > 1.0e-12f;
}

GSCResult GSCUiQuadProject(const GSCWorld* w, const GSCUiQuad* quad,
                           const GSCUiCamera* camera, uint32_t width,
                           uint32_t height, GSCUiProjectedVertex* out,
                           uint32_t* count)
{
    GM_Mat4 world_matrix, view, projection, view_projection;
    uint32_t i, n;
    if (count) *count = 0;
    if (!w || !gsc_ui_valid_quad(quad) || !gsc_ui_valid_camera(camera) ||
        !out || !count || width == 0 || height == 0) return GSC_ERR_ARG;
    if (!GSC_NodeAlive(w, quad->node)) return GSC_ERR_NOT_FOUND;
    n = GSCUiQuadVertexCount(quad);
    if (n == 0 || n > GSC_UI_QUAD_MAX_VERTICES) return GSC_ERR_STATE;
    if (GSC_GetWorldMatrix(w, quad->node, &world_matrix) != GSC_OK) return GSC_ERR_STATE;
    view = GM_Mat4LookAt(camera->eye, camera->target, camera->up);
    projection = GM_Mat4Persp(camera->fov_and_deg * 0.01745329251994329577f,
                              camera->aspect, camera->near_z, camera->far_z);
    view_projection = GM_Mat4Mul(&projection, &view);
    memset(out, 0, (size_t)n * sizeof *out);
    for (i = 0; i < n; i++) {
        GM_Vec3 world = GM_Mat4TransformPoint(&world_matrix, quad->vertices[i]);
        GM_Vec4 clip = GM_Mat4TransformVec4(&view_projection,
            (GM_Vec4){world.x, world.y, world.z, 1.0f});
        out[i].clip = clip;
        out[i].depth = clip.w;
        if (fabsf(clip.w) > 1.0e-8f) {
            float inv_w = 1.0f / clip.w;
            out[i].ndc = (GM_Vec3){clip.x * inv_w, clip.y * inv_w, clip.z * inv_w};
            out[i].screen_x = ((out[i].ndc.x + 1.0f) * 0.5f) * (float)width;
            out[i].screen_y = (1.0f - (out[i].ndc.y + 1.0f) * 0.5f) * (float)height;
            out[i].in_frustum = clip.w > 0.0f &&
                out[i].ndc.x >= -1.0f && out[i].ndc.x <= 1.0f &&
                out[i].ndc.y >= -1.0f && out[i].ndc.y <= 1.0f &&
                out[i].ndc.z >= -1.0f && out[i].ndc.z <= 1.0f;
        }
    }
    *count = n;
    return GSC_OK;
}
