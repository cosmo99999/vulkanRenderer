module lightingHelpers;


public float3 blinnPhongLighting(
  float3 normal,
  float3 lightPos,
  float3 lightColour,
  float3 worldPos,
  float3 viewPos,
  float3 diffuseColour,
  float3 specColour,
  float specularStrength,
  float roughness,
){
  float3 toLight = lightPos - worldPos;
  float dist2 = dot(toLight, toLight);
  float3 L = toLight * rsqrt(dist2);
  float3 V = normalize(viewPos - worldPos);
  float3 H = normalize(L + V);

  float a2 = pow(max(roughness, 0.05), 4.0);
  float shininess = 2.0 / a2 - 2.0;
  float specNorm = (shininess + 8.0) / (8.0 * 3.14159265);

  float NdotL = max(dot(normal, L), 0.0);
  float spec = pow(max(dot(normal, H), 0.0), shininess) * specNorm;

  float3 radiance = lightColour / dist2;
  return (diffuseColour / 3.14159265 + specColour * spec) * radiance * NdotL;
}
