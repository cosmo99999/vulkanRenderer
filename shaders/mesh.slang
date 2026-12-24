import libs.lightingHelpers;

struct VSInput {
    float3 inPosition;
    float2 texCoord;
};

struct UBO {
    float4x4 view;
    float4x4 model;
    float4x4 proj;
    float4x4 normalMatrix;
    float3 lightPos;
    float3 viewPos;
};

struct SSBO {
    float3 pos;
    float noise[100 * 100];
};


ConstantBuffer<UBO> ubo;
Sampler2D textures[4];

struct VSOutput
{
    float4 pos : SV_Position;
    float3 fragPos;
    float3 normal;
    float2 texCoord;
    nointerpolation uint instanceID;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;
    output.fragPos = mul(ubo.model, float4(input.inPosition, 1.0)).xyz;
    output.pos = mul(ubo.proj, mul(ubo.view, float4(output.fragPos, 1.0)));
    output.normal = normalize(mul(float3x3(ubo.normalMatrix), input.normal));
    output.texCoord = input.texCoord;
    return output;
}

float3 getNormalFromMap(float3 worldPos, float3 vertexNormal, float2 uv)
{
    float3 tangentNormal = textures[1].Sample(uv).xyz * 2.0 - 1.0;

    float3 Q1  = ddx(worldPos);
    float3 Q2  = ddy(worldPos);
    float2 st1 = ddx(uv);
    float2 st2 = ddy(uv);

    float3 N = normalize(vertexNormal);
    float3 T = normalize(Q1 * st2.y - Q2 * st1.y);
    float3 B = -normalize(cross(N, T));
    float3x3 TBN = float3x3(T, B, N);

    return normalize(mul(tangentNormal, TBN));
}
[shader("fragment")]
float4 fragMain(VSOutput vertIn): SV_TARGET {
    float3 norm = normalize(vertIn.normal);
    float3 lightColour = float3(1.0);

    float3 albedo = textures[0].Sample(vertIn.texCoord).xyz;
    float metallic = textures[2].Sample(vertIn.texCoord).x;
    float roughness = textures[3].Sample(vertIn.texCoord).x;
    float3 N = getNormalFromMap(vertIn.fragPos, vertIn.normal, vertIn.texCoord);
    float3 diffColour = albedo * (1.0 - metallic);
    float3 specColour = lerp(float3(0.04), albedo, metallic);
    float3 ambient = 0.03 * albedo;

    float3 colour = blinnPhongLighting(
            N,
            ubo.lightPos,
            lightColour,
            vertIn.fragPos,
            ubo.viewPos,
            diffColour,
            specColour,
            0.05,
            roughness
            );
    return float4(ambient + colour, 1.0);
}

