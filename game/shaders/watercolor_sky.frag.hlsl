// Pass 0: Monet Watercolor Backdrop & Alpine Sky Wash
// 2-octave Simplex noise UV edge displacement mimics wet pigment bleeding into cotton fibers.

Texture2D    uSkyTex   : register(t0, space2);
SamplerState uSkySamp  : register(s0, space2);
Texture2D    uToothTex : register(t1, space2);
SamplerState uToothSmp : register(s1, space2);

cbuffer SkyParams : register(b0, space3) {
    float4 uTimeParallax; // x=time_sec, y=cam_x, z=cam_y, w=wet_bleed_strength (default 0.008)
    float4 uMistColor;    // rgb=mist pigment, w=mist_density
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

float2 hash22(float2 p) {
    p = float2(dot(p, float2(127.1, 311.7)), dot(p, float2(269.5, 183.3)));
    return -1.0 + 2.0 * frac(sin(p) * 43758.5453123);
}

// 2D Simplex noise for organic wet-on-wet watercolor edge bleed
float simplex2d(float2 p) {
    const float K1 = 0.366025404; // (sqrt(3)-1)/2
    const float K2 = 0.211324865; // (3-sqrt(3))/6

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

    // Gentle bounded camera parallax on distant alpine watercolor peaks (zero edge-clamp smear)
    float2 parallax = clamp(float2(uTimeParallax.y * 0.00016, uTimeParallax.z * 0.00010), 0.0, 0.10);
    float2 base_uv = input.uv * float2(0.88, 0.90) + parallax;

    // 2-octave Simplex wet-edge pigment displacement
    float n1 = fbm2(base_uv * float2(5.5, 4.0) + float2(t * 0.035, 0.0));
    float n2 = fbm2(base_uv * float2(7.0, 5.5) + float2(-t * 0.025, 4.3));
    float2 wet_uv = saturate(base_uv + float2(n1, n2) * bleed);

    float3 sky = uSkyTex.Sample(uSkySamp, wet_uv).rgb;

    // Subtle granulation where pigment settles into cold-press paper valleys
    float tooth = uToothTex.Sample(uToothSmp, input.uv * float2(2.6, 1.5)).r;
    sky *= lerp(0.95, 1.04, tooth);

    // Drifting valley mist ribbon across the lower horizon
    float mist_wave = fbm2(input.uv * float2(3.2, 6.0) + float2(t * 0.06, 0.0)) * 0.5 + 0.5;
    float horizon_band = smoothstep(0.32, 0.72, input.uv.y) * (1.0 - smoothstep(0.78, 1.0, input.uv.y));
    float mist_alpha = horizon_band * mist_wave * uMistColor.w;
    sky = lerp(sky, uMistColor.rgb, saturate(mist_alpha));

    return float4(sky, 1.0);
}
