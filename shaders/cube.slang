import libs.lightingHelpers;

struct VSInput {
    float3 inPosition;
    float3 normal;
    float2 texCoord;
};

struct UniformBuffer {
    float4x4 view;
    float4x4 proj;
    float3 lightPos;
    float3 viewPos;
    int3 shapeDimensions;
};

struct InstanceData {
    float4x4 model;
    float4x4 normalMatrix;
    float3 worldPos;
    int3 indexInShape;
    float animationProgess;
}

ConstantBuffer<UniformBuffer> ubo;
StructuredBuffer<InstanceData> ssbo;
Sampler2D texture;

struct VSOutput
{
    float4 pos : SV_Position;
    float3 fragPos;
    float3 normal;
    float2 texCoord;
    nointerpolation uint instanceID;
};

[shader("vertex")]
VSOutput vertMain(VSInput input, uint32_t instanceID : SV_InstanceID) {
    VSOutput output;
    InstanceData me = ssbo[instanceID];
    output.fragPos = mul(me.model, float4(input.inPosition, 1.0)).xyz;
    output.pos = mul(ubo.proj, mul(ubo.view, float4(output.fragPos, 1.0)));
    output.instanceID = instanceID;
    output.normal = normalize(mul(float3x3(ssbo[instanceID].normalMatrix), input.normal));
    output.texCoord = input.texCoord;
    return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertIn): SV_TARGET {
    InstanceData me = ssbo[vertIn.instanceID];
    float3 normal = normalize(vertIn.normal);
    float3 lightColour = float3(1.0);
    float3 objectColour;
    float3 colour = phongLighting(
            normal,
            ubo.lightPos,
            vertIn.fragPos,
            ubo.viewPos,
            texture.Sample(vertIn.texCoord).xyz,
            lightColour,
            0.005,
            0.9,
            true
            );
    return float4(colour, 1.0);
}

