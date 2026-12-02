#version 450
// D3D6 MODULATE / MODULATEALPHA: texture x diffuse.
// ENHANCED LIGHTING (v_base.a = 1): the diffuse comes from the game's own light formula
// (d3ddll: colour = base x sum(light colour x intensity x (radius - d) / radius) + ambient), here per pixel
// instead of per corner, plus: a light behind a wall does not light its face, and spot lights (headlights).
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_color;
layout(location = 2) in vec3 v_wpos;
layout(location = 3) flat in vec4 v_base;
layout(location = 4) flat in vec4 v_amb;
layout(location = 5) flat in uvec4 v_l0;
layout(location = 6) flat in uvec4 v_l1;
layout(location = 0) out vec4 o_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
struct Light { vec4 pos_r; vec4 col_inv; vec4 spot; };   // xyz radius | rgb x intensity, 1 / radius | dir, cos (< -1: point)
layout(std430, set = 1, binding = 0) readonly buffer Lights { Light l[]; } u_l;

vec3 one(uint i, vec3 p, vec3 n)
{
    if (i == 0xFFFFu)
        return vec3(0.0);
    Light L = u_l.l[i];
    vec3 d = p - L.pos_r.xyz;
    float dist = length(d);
    float f = max(L.pos_r.w - dist, 0.0) * L.col_inv.w;
    if (f <= 0.0)
        return vec3(0.0);
    vec3 to = dist > 1e-4 ? -d / dist : vec3(0.0, 0.0, 1.0);
    // a face turned away from the light (a wall's far side): fade out over a small angle, so no light shines through
    f *= clamp(dot(n, to) * 4.0 + 1.0, 0.0, 1.0);
    if (L.spot.w > -1.5) {                                  // spot: full inside the cone, soft edge
        float c = dot(-to, L.spot.xyz);
        f *= smoothstep(L.spot.w, L.spot.w + 0.12, c);
    }
    return L.col_inv.rgb * f;
}

void main()
{
    vec4 t = texture(u_tex, v_uv);
    if (v_base.a < 0.5) {
        o_color = t * v_color;
        return;
    }
    vec3 n = cross(dFdx(v_wpos), dFdy(v_wpos));
    float nl = length(n);
    n = nl > 1e-12 ? n / nl : vec3(0.0, 0.0, 1.0);
    vec3 s = one(v_l0.x, v_wpos, n) + one(v_l0.y, v_wpos, n) + one(v_l0.z, v_wpos, n) + one(v_l0.w, v_wpos, n)
           + one(v_l1.x, v_wpos, n) + one(v_l1.y, v_wpos, n) + one(v_l1.z, v_wpos, n) + one(v_l1.w, v_wpos, n);
    vec3 c = clamp(v_base.rgb * s + v_amb.rgb, 0.0, 1.0);
    o_color = t * vec4(c, v_color.a);
}
