// Pass 2: Diegetic Crayon & Pastel Pass (world-locked Bayer & boiling cells, premultiplied alpha)
// - Boiling Edge Jitter quantized at 7 FPS (world-locked so cells never crawl during camera pan)
// - Cold-Press Paper Wax-Tooth Mask (pigment catches raised fibers, skips valleys)
// - Bayer 4x4 Pastel Dithering (world-locked chalky stippled bands)

Texture2D    uWorldTex  : register(t0, space2);
SamplerState uWorldSamp : register(s0, space2);
Texture2D    uCrayonTex : register(t1, space2);
SamplerState uCrayonSmp : register(s1, space2);
Texture2D    uToothTex  : register(t2, space2);
SamplerState uToothSamp : register(s2, space2);

cbuffer CrayonParams : register(b0, space3) {
    float4 uParams;     // x=time_sec, y=boil_fps (7.0), z=jitter_scale (0..1), w=wax_tooth_strength
    float4 uFirePos;    // xy=fire_px on 482x272, z=radius_px, w=intensity
    float4 uDhurwinPos; // xy=dhurwin_px on 482x272, z=radius_px, w=call_pulse (0..1)
    float4 uCanvas;     // xy=(482, 272), zw=(cam_int_x, cam_int_y)
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

float hash12(float2 p) {
    float3 p3 = frac(float3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return frac((p3.x + p3.y) * p3.z);
}

float bayer4x4(int2 px) {
    static const float kBayer[16] = {
         0.0 / 16.0,  8.0 / 16.0,  2.0 / 16.0, 10.0 / 16.0,
        12.0 / 16.0,  4.0 / 16.0, 14.0 / 16.0,  6.0 / 16.0,
         3.0 / 16.0, 11.0 / 16.0,  1.0 / 16.0,  9.0 / 16.0,
        15.0 / 16.0,  7.0 / 16.0, 13.0 / 16.0,  5.0 / 16.0
    };
    int x = px.x & 3;
    int y = px.y & 3;
    return kBayer[y * 4 + x];
}

float4 main(PSIn input) : SV_Target0 {
    float2 texel_size = 1.0 / uCanvas.xy;
    float2 px_coord = input.uv * uCanvas.xy;
    // Lock boil cells and Bayer stippling to exact world coordinates so panning never crawls!
    float2 world_px = px_coord - float2(1.0, 1.0) + uCanvas.zw;
    int2 world_ipx = int2(floor(world_px));

    float4 world = uWorldTex.Sample(uWorldSamp, input.uv);
    float3 premul = world.rgb;
    float out_alpha = world.a;

    // Quantized 7 FPS boiling time for hand-drawn wax-crayon life
    float step_t = floor(uParams.x * max(uParams.y, 1.0));
    float2 cell = floor(world_px * 0.25);
    float jx = (hash12(cell + float2(step_t * 1.7, 3.1)) - 0.5) * 1.2 * uParams.z;
    float jy = (hash12(cell + float2(9.2, step_t * 2.3)) - 0.5) * 1.2 * uParams.z;

    // Sample crayon sprite layer with +-0.6px boiling edge jitter
    float2 jitter_uv = saturate(input.uv + float2(jx, jy) * texel_size);
    float4 crayon = uCrayonTex.Sample(uCrayonSmp, jitter_uv);

    // World-locked cold-press wax-tooth heightmap
    float2 paper_uv = world_px / 256.0;
    float tooth = uToothTex.Sample(uToothSamp, paper_uv).r;
    float bayer = bayer4x4(world_ipx);

    // 1. Composite hand-drawn crayon sprites (Hint glyphs, Dhurwin halo, fire halo)
    if (crayon.a > 0.01) {
        float3 crayon_col = crayon.rgb / max(crayon.a, 0.001);
        float wax_catch = smoothstep(0.18, 0.78, tooth + (1.0 - uParams.w) * 0.55);
        float stipple = step(bayer * 0.85, crayon.a * lerp(0.55, 1.15, wax_catch));
        float blend = crayon.a * lerp(0.45, 0.92, stipple) * lerp(0.75, 1.0, wax_catch);
        float eff_a = saturate(blend * 0.72);
        if (out_alpha > 0.001) {
            float3 base_col = premul / out_alpha;
            float3 over_world =
                lerp(base_col, max(base_col, crayon_col), eff_a) + crayon_col * (blend * 0.18);
            premul = over_world * out_alpha + crayon_col * (eff_a * (1.0 - out_alpha));
        } else {
            premul = crayon_col * eff_a;
        }
        out_alpha = saturate(out_alpha + eff_a * (1.0 - out_alpha));
    }

    // 2. Diegetic Bayer-dithered campfire warm pastel glow on surrounding snow
    float2 fire_delta = (px_coord - uFirePos.xy) * float2(1.0, 1.38);
    float fire_dist = length(fire_delta);
    float fire_flicker = 1.0 + sin(step_t * 2.9) * 0.05 + cos(step_t * 4.3) * 0.03;
    float fire_rad = max(uFirePos.z * fire_flicker, 1.0);
    float fire_falloff = saturate(1.0 - fire_dist / fire_rad) * uFirePos.w;
    if (fire_falloff > 0.01) {
        float dithered = fire_falloff + (bayer - 0.5) * 0.24 + (tooth - 0.5) * 0.16;
        float3 candle_wax    = float3(247.0, 227.0, 190.0) / 255.0; // #F7E3BE
        float3 lantern_ochre = float3(217.0, 167.0,  96.0) / 255.0; // #D9A760
        float3 ember_apricot = float3(232.0, 155.0, 124.0) / 255.0; // #E89B7C

        float3 glow_col = ember_apricot;
        float glow_alpha = 0.0;
        if (dithered > 0.64) {
            glow_col = candle_wax;
            glow_alpha = 0.44;
        } else if (dithered > 0.36) {
            glow_col = lantern_ochre;
            glow_alpha = 0.34;
        } else if (dithered > 0.14) {
            glow_col = ember_apricot;
            glow_alpha = 0.22;
        }
        float ga = saturate(glow_alpha * lerp(0.78, 1.15, tooth));
        if (ga > 0.001) {
            premul = glow_col * ga + premul * (1.0 - ga);
            out_alpha = saturate(ga + out_alpha * (1.0 - ga));
        }
    }

    // 3. Dhurwin's subtle boiling wax-crayon aura + "Call Dhurwin" pastel chalk ripple
    float2 dh_delta = (px_coord - uDhurwinPos.xy) * float2(1.0, 1.12);
    float dh_dist = length(dh_delta);
    float dh_rad = max(uDhurwinPos.z, 1.0);
    float dh_ring = smoothstep(dh_rad, dh_rad * 0.35, dh_dist) * 0.36;
    float pulse = uDhurwinPos.w;
    if (pulse > 0.01) {
        float wave_r = (1.0 - pulse) * 78.0 + 14.0;
        float wave_band = 1.0 - saturate(abs(dh_dist - wave_r) / 6.5);
        dh_ring = max(dh_ring, wave_band * pulse * 0.85);
    }
    if (dh_ring > 0.02) {
        float chalk_hit = step(bayer * 0.9, dh_ring * lerp(0.55, 1.25, tooth));
        float3 pastel_apricot = float3(232.0, 155.0, 124.0) / 255.0;
        float3 pastel_cream   = float3(247.0, 227.0, 190.0) / 255.0;
        float3 aura_col = lerp(pastel_apricot, pastel_cream, saturate(dh_ring * 1.4));
        float aa = saturate(chalk_hit * dh_ring * 0.55);
        if (aa > 0.001) {
            premul = aura_col * aa + premul * (1.0 - aa);
            out_alpha = saturate(aa + out_alpha * (1.0 - aa));
        }
    }

    return float4(premul, out_alpha);
}
