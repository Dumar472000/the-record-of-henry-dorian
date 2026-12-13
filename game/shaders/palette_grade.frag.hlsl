// Pass 3: Emotional Palette LUT & Warmth Grading (preserves premultiplied alpha over decoupled sky)
// Strictly forbids pure #000000 and #FFFFFF.

Texture2D    uSceneTex  : register(t0, space2);
SamplerState uSceneSamp : register(s0, space2);

cbuffer GradeParams : register(b0, space3) {
    float4 uShadowTint;    // rgb=shadow pigment, w=grade_strength (0..1)
    float4 uMidtoneTint;   // rgb=midtone pigment, w=saturation (default 1.04)
    float4 uHighlightTint; // rgb=highlight pigment, w=warm_sat_boost
    float4 uWarmCenter;    // xy=warm_center_uv, z=radius_uv, w=warm_strength
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

float4 main(PSIn input) : SV_Target0 {
    float4 scene = uSceneTex.Sample(uSceneSamp, input.uv);
    if (scene.a < 0.001) {
        return float4(0.0, 0.0, 0.0, 0.0);
    }

    float3 col = scene.rgb / scene.a;
    float lum = dot(col, float3(0.299, 0.587, 0.114));

    // Three-zone pigment tint weights (shadow / midtone / highlight)
    float w_shadow = 1.0 - smoothstep(0.12, 0.48, lum);
    float w_high   = smoothstep(0.58, 0.92, lum);
    float w_mid    = saturate(1.0 - w_shadow - w_high);

    float3 tint = uShadowTint.rgb * w_shadow + uMidtoneTint.rgb * w_mid + uHighlightTint.rgb * w_high;
    float3 graded = lerp(col, col * tint * 1.12, uShadowTint.w);

    // Radial firelight / Dhurwin warmth saturation lift
    float2 d = (input.uv - uWarmCenter.xy) * float2(16.0 / 9.0, 1.0);
    float warm_mask = saturate(1.0 - length(d) / max(uWarmCenter.z, 0.001)) * uWarmCenter.w;
    float sat = uMidtoneTint.w + warm_mask * uHighlightTint.w;
    float graded_lum = dot(graded, float3(0.299, 0.587, 0.114));
    graded = lerp(float3(graded_lum, graded_lum, graded_lum), graded, sat);

    // Gentle warm amber lift inside hearth radius
    float3 hearth_tint = float3(247.0, 227.0, 190.0) / 255.0;
    graded = lerp(graded, graded * hearth_tint * 1.06, warm_mask * 0.25);

    // Art Bible hard guard: never output pure #000000 or sterile #FFFFFF
    float3 wet_ink_floor = float3(24.0, 28.0, 50.0) / 255.0;    // Prussian Midnight #181C32
    float3 paper_ceil    = float3(247.0, 232.0, 206.0) / 255.0; // Warm Cold-Press Cream cap
    graded = clamp(graded, wet_ink_floor * 0.85, paper_ceil);

    return float4(graded * scene.a, scene.a);
}
