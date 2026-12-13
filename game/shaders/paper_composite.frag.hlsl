// Pass 4: Unified Cold-Press Paper Canvas Composite + Diegetic Frost/Dread Vignette
// Composites the crisp sub-pixel-shifted 482x272 pixel world (POINT filtered, zero mixels!)
// over the smooth 960x540 Monet watercolor sky (LINEAR filtered, zero jitter!), then multiplies
// seamless cold-press cotton paper at 10-18% opacity with continuous camera drift.

Texture2D    uGradedTex  : register(t0, space2);
SamplerState uPointSamp  : register(s0, space2);
Texture2D    uPaperTex   : register(t1, space2);
SamplerState uPaperSamp  : register(s1, space2);
Texture2D    uToothTex   : register(t2, space2);
SamplerState uToothSamp  : register(s2, space2);
Texture2D    uSkyTex     : register(t3, space2);
SamplerState uSkySamp    : register(s3, space2);

cbuffer PaperParams : register(b0, space3) {
    float4 uPaper;      // x=paper_opacity (0.14), y=cam_x, z=cam_y, w=time_sec
    float4 uSurvival;   // x=warmth (0..100), y=dread (0..100), z=collapse_fade (0..1), w=journal_open (0/1)
    float4 uCameraFrac; // xy=subpixel cam_frac [0,1), zw=(480, 270) logical canvas
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

float4 main(PSIn input) : SV_Target0 {
    float3 col;
    if (uSurvival.w < 0.5) {
        // 1. Silky smooth continuous-parallax Monet watercolor backdrop (zero jitter!)
        float3 sky_col = uSkyTex.Sample(uSkySamp, input.uv).rgb;

        // 2. Crisp nearest-neighbor 482x272 pixel-art world shifted smoothly by cam_frac (zero mixels!)
        float2 world_px = input.uv * uCameraFrac.zw + float2(1.0, 1.0) + uCameraFrac.xy;
        float2 sample_uv = world_px / (uCameraFrac.zw + float2(2.0, 2.0));
        float4 world = uGradedTex.Sample(uPointSamp, sample_uv);

        // Premultiplied alpha composite over watercolor sky (zero dark edge halos!)
        col = sky_col * (1.0 - world.a) + world.rgb;
    } else {
        col = uGradedTex.Sample(uPointSamp, input.uv).rgb;
    }

    // Seamless cold-press watercolor paper with continuous camera-linked drift (0.15x)
    float2 aspect_tile = float2(3.75, 2.11);
    float2 paper_uv = input.uv * aspect_tile + float2(uPaper.y, uPaper.z) * (0.15 / 256.0);
    float3 paper_albedo = uPaperTex.Sample(uPaperSamp, paper_uv).rgb;
    float tooth = uToothTex.Sample(uToothSamp, paper_uv).r;

    // Multiply cold-press paper at 10-18% opacity (default 14%) without muddying contrast
    float opacity = clamp(uPaper.x, 0.0, 0.25);
    float3 multiplied = col * lerp(float3(1.0, 1.0, 1.0), paper_albedo * 1.06, opacity);
    // Subtle raised-fiber micro-highlight so cotton texture feels tactile
    multiplied += (tooth - 0.5) * (opacity * 0.14);

    // Radial edge factor for diegetic survival cues
    float2 centered = input.uv * 2.0 - 1.0;
    float edge_dist = length(centered * float2(0.82, 1.0));

    // Diegetic Hypothermia Frost Crystallization when Warmth < 35
    float warmth = uSurvival.x;
    if (warmth < 35.0) {
        float frost_t = saturate((35.0 - warmth) / 35.0);
        float crystal_mask = smoothstep(0.46 - frost_t * 0.24, 1.02, edge_dist + (tooth - 0.42) * 0.42);
        float3 frost_wash = float3(148.0, 176.0, 206.0) / 255.0; // Glacial Frost
        float3 frost_rim  = float3(237.0, 234.0, 225.0) / 255.0; // #EDEAE1
        float3 frost_col  = lerp(frost_wash, frost_rim, smoothstep(0.42, 0.86, tooth));
        multiplied = lerp(multiplied, frost_col, crystal_mask * frost_t * 0.78);
    }

    // Diegetic Dread Charcoal Vignette Tremor when Dread > 50 (Prussian Midnight, never #000000)
    float dread = uSurvival.y;
    if (dread > 50.0) {
        float dread_t = saturate((dread - 50.0) / 50.0);
        float tremor = sin(floor(uPaper.w * 7.0) * 11.3) * 0.04 * dread_t;
        float vig = smoothstep(0.48 - dread_t * 0.18, 1.18, edge_dist + tremor + (0.5 - tooth) * 0.28);
        float3 prussian_ink = float3(24.0, 28.0, 50.0) / 255.0; // #181C32
        multiplied = lerp(multiplied, prussian_ink, vig * dread_t * 0.68);
    }

    // Soft watercolor Cold-Press Cream fade when Henry collapses in the snow
    float collapse_t = saturate(uSurvival.z);
    if (collapse_t > 0.001) {
        float3 cold_cream = float3(237.0, 234.0, 225.0) / 255.0; // #EDEAE1
        multiplied = lerp(multiplied, cold_cream, collapse_t * 0.92);
    }

    // Final guarantee: no pure #000000 or pure #FFFFFF anywhere on screen
    float3 min_pigment = float3(24.0, 28.0, 50.0) / 255.0;
    float3 max_pigment = float3(247.0, 234.0, 212.0) / 255.0;
    multiplied = clamp(multiplied, min_pigment * 0.9, max_pigment);

    return float4(multiplied, 1.0);
}
