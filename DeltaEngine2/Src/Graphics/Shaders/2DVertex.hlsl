#ifdef __spirv__
[[vk::binding(0, 0)]]
#endif
cbuffer UiConstants
{
    float4x4 ortho_proj;
};

struct VSInput
{
    float2 pos : POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
    float4 rect_size_and_radius : TEXCOORD1;
    float4 border_color : COLOR1;
    uint mode : BLENDINDICES0;
};

struct VSOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
    float4 rect_size_and_radius : TEXCOORD1;
    float4 border_color : COLOR1;
    nointerpolation uint mode : TEXCOORD2;
};

VSOutput VSMain(VSInput input)
{
    VSOutput output;
    output.position = mul(ortho_proj, float4(input.pos, 0.0, 1.0));
    output.uv = input.uv;
    output.color = input.color;
    output.rect_size_and_radius = input.rect_size_and_radius;
    output.border_color = input.border_color;
    output.mode = input.mode;
    return output;
}