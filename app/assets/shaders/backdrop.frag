#version 450

layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform U {
    vec4 top;
    vec4 bottom;
    vec4 params; // x/y: target size, z: vignette strength
} u;

// QRhiWidget 合成时暗部会整体抬亮约 7 个色阶（sRGB 处理差异），
// 这里对主题色做等量回退，保证盘面区与主题 surface 色一致。
void main() {
    vec2 d = v_uv - 0.5;
    float vig = smoothstep(0.82, 0.30, length(d * vec2(1.12, 1.0)));
    vec3 col = mix(u.bottom.rgb, u.top.rgb, v_uv.y);
    col = clamp(col - vec3(0.027), 0.0, 1.0);
    col *= mix(1.0 - u.params.z, 1.0, vig);
    fragColor = vec4(col, 1.0);
}
