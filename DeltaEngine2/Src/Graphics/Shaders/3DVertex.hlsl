#ifdef __spirv__
[[vk::binding(0, 0)]]
#endif
cbuffer PerFrame
{
    float4x4 view_proj;
    float3 camera_position;
    uint active_light_count;
    float3 sun_direction;
    float sun_intensity;
    float3 sun_color;
    float ambient_intensity;
    float3 ambient_color;
    float pad0;
};

#ifdef __spirv__
[[vk::binding(1, 0)]]
#endif
cbuffer PerObject
{
    float4x4 world;
    float4x4 normal_matrix;
    float4 base_color;
    float specular_strength;
    float shininess;
    float2 pad1;
};

struct VSInput
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

struct VSOutput
{
    float4 position : SV_Position;
    float3 world_position : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float2 uv : TEXCOORD2;
    float4 color : COLOR0;
};

VSOutput VSMain(VSInput input)
{
    VSOutput output;
    float4 world_position = mul(world, float4(input.position, 1.0));

    output.position = mul(view_proj, world_position);
    output.world_position = world_position.xyz;
    output.normal = normalize(mul((float3x3)normal_matrix, input.normal));
    output.uv = input.uv;
    output.color = input.color;
    return output;
}