// Fullscreen texture blit for Henry's Sketchbook Journal spread and soft watercolor fade.

Texture2D    uSrcTex  : register(t0, space2);
SamplerState uSrcSamp : register(s0, space2);

cbuffer BlitParams : register(b0, space3) {
    float4 uTintFade; // rgb=tint, w=fade_to_cream (0..1)
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

float4 main(PSIn input) : SV_Target0 {
    float3 col = uSrcTex.Sample(uSrcSamp, input.uv).rgb * uTintFade.rgb;
    float3 cream = float3(237.0, 234.0, 225.0) / 255.0; // Cold-Press Cream #EDEAE1
    col = lerp(col, cream, saturate(uTintFade.w));
    return float4(col, 1.0);
}
