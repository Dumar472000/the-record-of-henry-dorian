// Pass 1: Crisp Oblique Pixel-Art World & Contact Shadow Fragment Shader

Texture2D    uAtlasTex  : register(t0, space2);
SamplerState uAtlasSamp : register(s0, space2);

struct PSIn {
    float4 pos        : SV_Position;
    float2 uv         : TEXCOORD0;
    float4 color      : TEXCOORD1;
    float  effect_tag : TEXCOORD2;
};

float4 main(PSIn input) : SV_Target0 {
    // Contact shadow mode (effect_tag == 2.0): crisp pixelated oblique oval in Alpine Blue-Gray
    if (input.effect_tag > 1.5 && input.effect_tag < 2.5) {
        float2 q = (floor(input.uv * float2(16.0, 8.0)) + 0.5) / float2(16.0, 8.0);
        float2 p = q * 2.0 - 1.0;
        float dist_sq = dot(p, p);
        clip(1.0 - dist_sq);
        float rim = (dist_sq > 0.72) ? 0.62 : 1.0;
        return float4(input.color.rgb, input.color.a * rim);
    }

    // Solid pixel particle mode (effect_tag >= 2.5)
    if (input.effect_tag >= 2.5) {
        return input.color;
    }

    // Crisp nearest-neighbor pixel sprite sampling
    float4 texel = uAtlasTex.Sample(uAtlasSamp, input.uv);
    if (input.effect_tag < 0.5) {
        // Hard alpha cutout for razor-sharp world pixel art
        clip(texel.a - 0.5);
        return float4(texel.rgb * input.color.rgb, input.color.a);
    }

    // Crayon / pastel sprite written into Pass 2 mask target
    clip(texel.a - 0.05);
    return texel * input.color;
}
