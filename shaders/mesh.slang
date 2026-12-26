import libs.lightingHelpers;

struct VSInput {
    float3 inPosition;
    uint32_t2 texCoord;
};

struct UBO {
    float4x4 view;
    float4x4 proj;
    float4 lightPos;
    float4 viewPos;
    float chunkHeightMod;
};

static const int MESH_FIDELITY = 250;
struct SSBO {
    float4 pos;
    float4x4 model;
    float noise[MESH_FIDELITY * MESH_FIDELITY];
};


ConstantBuffer<UBO> ubo;
StructuredBuffer<SSBO> ssbo;

struct VSOutput
{
    float4 pos : SV_Position;
    float3 fragPos;
    int2 texCoord;
    float3 normal;
    nointerpolation uint noiseIndex;
    nointerpolation uint instanceID;
};

[shader("vertex")]
VSOutput vertMain(VSInput input, int instanceID : SV_InstanceID) {
    VSOutput output;
    int index = input.texCoord.y * MESH_FIDELITY + input.texCoord.x;
    input.inPosition.y += ssbo[instanceID].noise[index] * ubo.chunkHeightMod;
    output.fragPos = mul(ssbo[instanceID].model, float4(input.inPosition, 1.0)).xyz;
    output.pos = mul(ubo.proj, mul(ubo.view, float4(output.fragPos, 1.0)));
    output.noiseIndex = index;
    output.instanceID = instanceID;
    return output;
}


[shader("fragment")]
float4 fragMain(VSOutput vertIn): SV_TARGET {
    float3 dx = ddx(vertIn.fragPos);
    float3 dy = ddy(vertIn.fragPos);
    float3 worldNormal = normalize(cross(dy, dx));
    float3 colour = float3(ssbo[vertIn.instanceID].noise[vertIn.noiseIndex]);
    return float4(colour, 1.0);
}

