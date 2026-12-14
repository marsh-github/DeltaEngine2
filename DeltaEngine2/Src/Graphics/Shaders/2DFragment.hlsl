#ifdef __spirv__
[[vk::binding(0, 0)]]
#endif
cbuffer UiConstants
{
    float4x4 ortho_proj;
};

#ifdef __spirv__
[[vk::binding(1, 0)]]
#endif
Texture2D<float4> ui_texture;

#ifdef __spirv__
[[vk::binding(2, 0)]]
#endif
SamplerState ui_sampler;

struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
    float4 rect_size_and_radius : TEXCOORD1;
    float4 border_color : COLOR1;
    nointerpolation uint mode : TEXCOORD2;
};

float RoundedRectDistance(float2 local_position, float2 half_extent, float radius)
{
    float2 corner = abs(local_position) - half_extent + radius;
    return length(max(corner, float2(0.0, 0.0))) + min(max(corner.x, corner.y), 0.0) - radius;
}

float CoverageFromDistance(float distance)
{
    float aa_width = max(fwidth(distance), 1.0e-5);
    return 1.0 - smoothstep(-aa_width, aa_width, distance);
}

float4 ComposeRoundedBox(float4 fill_color, float4 border_color, float2 uv, float4 size_and_radius)
{
    float2 size = max(size_and_radius.xy, float2(0.0, 0.0));
    float2 half_extent = size * 0.5;
    float radius = clamp(size_and_radius.z, 0.0, min(half_extent.x, half_extent.y));
    float border_thickness = max(size_and_radius.w, 0.0);
    float2 local_position = (uv - 0.5) * size;

    float outer_distance = RoundedRectDistance(local_position, half_extent, radius);
    float outer_coverage = CoverageFromDistance(outer_distance);
    float inner_coverage = outer_coverage;

    if (border_thickness > 0.0)
    {
        if (border_thickness >= min(half_extent.x, half_extent.y))
        {
            inner_coverage = 0.0;
        }
        else
        {
            float2 inner_half_extent = half_extent - border_thickness;
            float inner_radius = clamp(radius - border_thickness, 0.0, min(inner_half_extent.x, inner_half_extent.y));
            float inner_distance = RoundedRectDistance(local_position, inner_half_extent, inner_radius);
            inner_coverage = CoverageFromDistance(inner_distance);
        }
    }

    float border_alpha = border_color.a * saturate(outer_coverage - inner_coverage);
    float fill_alpha = fill_color.a * inner_coverage;
    float output_alpha = border_alpha + fill_alpha * (1.0 - border_alpha);
    float3 output_rgb = border_color.rgb * border_alpha + fill_color.rgb * fill_alpha * (1.0 - border_alpha);

    return float4(output_rgb, output_alpha);
}

float Median3(float3 value)
{
    return max(min(value.r, value.g), min(max(value.r, value.g), value.b));
}

float4 PSMain(PSInput input) : SV_Target0
{
    if (input.mode == 0u)
    {
        return ComposeRoundedBox(input.color, input.border_color, input.uv, input.rect_size_and_radius);
    }

    if (input.mode == 1u)
    {
        float4 image_color = ui_texture.Sample(ui_sampler, input.uv) * input.color;
        return ComposeRoundedBox(image_color, input.border_color, input.uv, input.rect_size_and_radius);
    }

    if (input.mode == 2u)
    {
        float4 glyph_sample = ui_texture.Sample(ui_sampler, input.uv);
        float coverage = glyph_sample.r;
        
        if (max(glyph_sample.g, glyph_sample.b) > 0.0)
        {
            float distance = Median3(glyph_sample.rgb);
            float aa_width = max(fwidth(distance), 1.0e-5);
            coverage = smoothstep(0.5 - aa_width, 0.5 + aa_width, distance);
        }

        float alpha = input.color.a * coverage;
        return float4(input.color.rgb * alpha, alpha);
    }

    return float4(0.0, 0.0, 0.0, 0.0);
}