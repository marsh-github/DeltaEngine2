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

struct Light
{
    float4 position_and_type;
    float4 direction_and_range;
    float4 color_and_brightness;
    float4 params;
};

#ifdef __spirv__
[[vk::binding(2, 0)]]
#endif
cbuffer Lights
{
    Light lights[32];
};

#ifdef __spirv__
[[vk::binding(3, 0)]]
#endif
Texture2D<float4> albedo_texture;

#ifdef __spirv__
[[vk::binding(4, 0)]]
#endif
SamplerState albedo_sampler;

struct PSInput
{
    float4 position : SV_Position;
    float3 world_position : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float2 uv : TEXCOORD2;
    float4 color : COLOR0;
};

float3 SafeNormalize(float3 value)
{
    float length_squared = dot(value, value);
    return length_squared > 1.0e-8 ? value * rsqrt(length_squared) : float3(0.0, 0.0, 0.0);
}

float3 EvaluateBlinnPhong(float3 albedo, float3 normal, float3 view_direction, float3 light_direction, float3 light_color, float exponent, float specular)
{
    float diffuse_factor = saturate(dot(normal, light_direction));
    if (diffuse_factor <= 0.0)
    {
        return float3(0.0, 0.0, 0.0);
    }

    float3 half_vector = SafeNormalize(light_direction + view_direction);
    float specular_factor = pow(max(saturate(dot(normal, half_vector)), 1.0e-4), max(exponent, 0.0));

    return light_color * (albedo * diffuse_factor + specular * specular_factor);
}

float4 PSMain(PSInput input) : SV_Target0
{
    float4 albedo = albedo_texture.Sample(albedo_sampler, input.uv) * base_color * input.color;
    float3 normal = SafeNormalize(input.normal);
    float3 view_direction = SafeNormalize(camera_position - input.world_position);

    float3 lighting = albedo.rgb * ambient_color * ambient_intensity;
    float3 normalized_sun_direction = SafeNormalize(sun_direction);
    lighting += EvaluateBlinnPhong(albedo.rgb, normal, view_direction, normalized_sun_direction, sun_color * sun_intensity, shininess, specular_strength);

    uint light_count = min(active_light_count, 32u);
    for (uint i = 0u; i < light_count; ++i)
    {
        Light light = lights[i];
        float light_type = light.position_and_type.w;
        float3 emitter_position = light.position_and_type.xyz;
        float3 light_direction;
        float distance_to_light;

        if (light_type == 2.0)
        {
            float3 forward = SafeNormalize(light.direction_and_range.xyz);
            float3 reference_axis = abs(forward.y) < 0.999 ? float3(0.0, 1.0, 0.0) : float3(1.0, 0.0, 0.0);
            float3 right = SafeNormalize(cross(forward, reference_axis));
            float3 up = SafeNormalize(cross(right, forward));
            float2 half_size = max(light.params.xy, float2(0.0, 0.0)) * 0.5;
            float3 from_emitter = input.world_position - emitter_position;
            float2 projected = float2(dot(from_emitter, right), dot(from_emitter, up));
            float2 nearest_point = clamp(projected, -half_size, half_size);
            float3 closest_emitter_point = emitter_position + right * nearest_point.x + up * nearest_point.y;
            float3 to_emitter = closest_emitter_point - input.world_position;
            distance_to_light = length(to_emitter);
            light_direction = SafeNormalize(to_emitter);
        }
        else
        {
            float3 to_emitter = emitter_position - input.world_position;
            distance_to_light = length(to_emitter);
            light_direction = SafeNormalize(to_emitter);
        }

        float range = light.direction_and_range.w;
        if (range <= 0.0)
        {
            continue;
        }

        float range_factor = 1.0 - saturate(distance_to_light / range);
        float attenuation = range_factor * range_factor;
        float3 light_color = light.color_and_brightness.rgb * light.color_and_brightness.a * attenuation;

        if (light_type == 1.0)
        {
            float3 spot_direction = SafeNormalize(light.direction_and_range.xyz);
            float cone_factor = smoothstep(light.params.y, light.params.x, dot(-light_direction, spot_direction));
            light_color *= cone_factor;
        }
        else if (light_type == 2.0)
        {
            float3 forward = SafeNormalize(light.direction_and_range.xyz);
            light_color *= max(dot(-light_direction, forward), 0.0);
        }

        lighting += EvaluateBlinnPhong(albedo.rgb, normal, view_direction, light_direction, light_color, shininess, specular_strength);
    }

    return float4(lighting, albedo.a);
}