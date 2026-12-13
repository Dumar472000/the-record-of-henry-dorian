// Pass 0: Monet Watercolor Backdrop & Alpine Sky Wash (rendered at 960x540 continuous parallax)
// Decoupled from the 482x272 integer pixel world so distant watercolor mountains glide at native
// monitor refresh rate with zero sub-pixel sawtooth jitter.

Texture2D    uSkyTex   : register(t0, space2);
SamplerState uSkySamp  : register(s0, space2);
Texture2D    uToothTex : register(t1, space2);
SamplerState uToothSmp : register(s1, space2);

cbuffer SkyParams : register(b0, space3) {
    float4 uTimeParallax;  // x=time_sec, y=continuous cam_x, z=continuous cam_y, w=wet_bleed_strength
    float4 uMistColor;     // rgb=mist pigment, w=mist_density
    float4 uShadowTint;    // rgb=shadow pigment, w=grade_strength
    float4 uMidtoneTint;   // rgb=midtone pigment, w=saturation
    float4 uHighlightTint; // rgb=highlight pigment, w=unused
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

float2 hash22(float2 p) {
    p = float2(dot(p, float2(127.1, 311.7)), dot(p, float2(269.5, 183.3)));
    return -1.0 + 2.0 * frac(sin(p) * 43758.5453123);
}

float simplex2d(float2 p) {
    const float K1 = 0.366025404;
    const float K2 = 0.211324865;

    float2 i = floor(p + (p.x + p.y) * K1);
    float2 a = p - i + (i.x + i.y) * K2;
    float2 o = (a.x > a.y) ? float2(1.0, 0.0) : float2(0.0, 1.0);
    float2 b = a - o + K2;
    float2 c = a - 1.0 + 2.0 * K2;

    float3 h = max(0.5 - float3(dot(a, a), dot(b, b), dot(c, c)), 0.0);
    float3 n = h * h * h * h * float3(
        dot(a, hash22(i + 0.0)),
        dot(b, hash22(i + o)),
        dot(c, hash22(i + 1.0))
    );
    return dot(n, float3(70.0, 70.0, 70.0));
}

float fbm2(float2 p) {
    return simplex2d(p) * 0.65 + simplex2d(p * 2.03 + float2(7.1, 3.4)) * 0.35;
}

float4 main(PSIn input) : SV_Target0 {
    float t = uTimeParallax.x;
    float bleed = uTimeParallax.w;

    // Continuous smooth bounded camera parallax (zero integer snapping, zero edge-clamp smear)
    float2 parallax = clamp(float2(uTimeParallax.y * 0.00016, uTimeParallax.z * 0.00010), 0.0, 0.10);
    float2 base_uv = input.uv * float2(0.88, 0.90) + parallax;

    // 2-octave Simplex wet-edge pigment displacement
    float n1 = fbm2(base_uv * float2(5.5, 4.0) + float2(t * 0.035, 0.0));
    float n2 = fbm2(base_uv * float2(7.0, 5.5) + float2(-t * 0.025, 4.3));
    float2 wet_uv = saturate(base_uv + float2(n1, n2) * bleed);

    float3 sky = uSkyTex.Sample(uSkySamp, wet_uv).rgb;

    // Subtle granulation locked smoothly to sky parallax
    float tooth = uToothTex.Sample(uToothSmp, base_uv * float2(2.6, 1.5)).r;
    sky *= lerp(0.95, 1.04, tooth);

    // Drifting valley mist ribbon across the lower horizon
    float mist_wave = fbm2(base_uv * float2(3.2, 6.0) + float2(t * 0.06, 0.0)) * 0.5 + 0.5;
    float horizon_band = smoothstep(0.32, 0.72, input.uv.y) * (1.0 - smoothstep(0.78, 1.0, input.uv.y));
    float mist_alpha = horizon_band * mist_wave * uMistColor.w;
    sky = lerp(sky, uMistColor.rgb, saturate(mist_alpha));

    // Match Act emotional palette grade directly on the sky backdrop
    float lum = dot(sky, float3(0.299, 0.587, 0.114));
    float w_shadow = 1.0 - smoothstep(0.12, 0.48, lum);
    float w_high   = smoothstep(0.58, 0.92, lum);
    float w_mid    = saturate(1.0 - w_shadow - w_high);
    float3 tint = uShadowTint.rgb * w_shadow + uMidtoneTint.rgb * w_mid + uHighlightTint.rgb * w_high;
    float3 graded = lerp(sky, sky * tint * 1.12, uShadowTint.w);

    float graded_lum = dot(graded, float3(0.299, 0.587, 0.114));
    graded = lerp(float3(graded_lum, graded_lum, graded_lum), graded, uMidtoneTint.w);

    float3 wet_ink_floor = float3(24.0, 28.0, 50.0) / 255.0;
    float3 paper_ceil    = float3(247.0, 232.0, 206.0) / 255.0;
    graded = clamp(graded, wet_ink_floor * 0.85, paper_ceil);

    return float4(graded, 1.0);
}
