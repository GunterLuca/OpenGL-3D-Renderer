#version 410 core

in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;

in vec4 fragPosLightSpace;

out vec4 fColor;

uniform vec3 lightDir;
uniform vec3 lightColor;
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D shadowMap;

// ===== LAMP (POINT LIGHT) =====
uniform int lampEnabled;
uniform vec3 lampPosEye;
uniform vec3 lampColor;
uniform float lampIntensity;
// ==============================

// ===== FOG UNIFORMS =====
uniform int   fogEnabled;   // 0 = off, 1 = on
uniform float fogDensity;   // ex: 0.02 .. 0.08
uniform vec3  fogColor;     // VEC3

vec3 ambient;
float ambientStrength = 0.4f;
vec3 diffuse;
vec3 specular;
float specularStrength = 0.5f;
float shininess = 32.0f;

void computeLightComponents()
{
    vec3 cameraPosEye = vec3(0.0f);
    vec3 normalEye = normalize(fNormal);
    vec3 lightDirN = normalize(lightDir);
    vec3 viewDirN = normalize(cameraPosEye - fPosEye.xyz);

    ambient = ambientStrength * lightColor;
    diffuse = max(dot(normalEye, lightDirN), 0.0f) * lightColor;

    vec3 reflection = reflect(-lightDirN, normalEye);
    float specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess);
    specular = specularStrength * specCoeff * lightColor;
}

float computeShadow()
{
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    if (projCoords.z > 1.0) return 0.0;

    projCoords = projCoords * 0.5 + 0.5;

    // in afara shadow map-ului
    if (projCoords.x < 0.0 || projCoords.x > 1.0 ||
        projCoords.y < 0.0 || projCoords.y > 1.0)
        return 0.0;

    float currentDepth = projCoords.z;

    float ndotl = max(dot(normalize(fNormal), normalize(lightDir)), 0.0);
    float bias = max(0.0035 * (1.0 - ndotl), 0.0015);

    vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
    float shadow = 0.0;

    for(int x = -1; x <= 1; x++)
    for(int y = -1; y <= 1; y++)
    {
        float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
        shadow += (currentDepth - bias > pcfDepth) ? 1.0 : 0.0;
    }

    shadow /= 9.0;
    return shadow;
}

float computeFogFactor()
{
    float fragmentDistance = length(fPosEye.xyz);
    float fogFactor = exp(-pow(fragmentDistance * fogDensity, 2.0));
    return clamp(fogFactor, 0.0, 1.0);
}

// ===== LAMP CONTRIBUTION (eye space point light) =====
vec3 computeLampContribution(vec3 normalEye, vec3 viewDirN, vec3 diffTex, vec3 specTex)
{
    vec3 P = fPosEye.xyz;

    vec3 Lvec = lampPosEye - P;
    float dist = length(Lvec);
    vec3 L = normalize(Lvec);

    // diffuse
    float NdotL = max(dot(normalEye, L), 0.0);
    vec3 diffuseLamp = NdotL * lampColor * lampIntensity;

    // specular (phong)
    vec3 R = reflect(-L, normalEye);
    float specCoeff = pow(max(dot(viewDirN, R), 0.0), shininess);
    vec3 specLamp = specularStrength * specCoeff * lampColor * lampIntensity;

    // attenuation (tune if needed)
    float constant  = 1.0;
    float linear    = 0.35;
    float quadratic = 0.44;
    float atten = 1.0 / (constant + linear * dist + quadratic * dist * dist);

    // apply textures
    diffuseLamp *= diffTex;
    specLamp    *= specTex;

    return (diffuseLamp + specLamp) * atten;
}
// ====================================================

void main()
{
    computeLightComponents();

    vec4 colorFromTexture = texture(diffuseTexture, fTexCoords);
    if(colorFromTexture.a < 0.1)
        discard;

    vec3 diffTex = colorFromTexture.rgb;
    vec3 specTex = texture(specularTexture, fTexCoords).rgb;

    ambient *= diffTex;
    diffuse *= diffTex;
    specular *= specTex;

    float shadow = computeShadow();
    diffuse  *= (1.0 - shadow);
    specular *= (1.0 - shadow);

    // ===== ADD LAMP LIGHT =====
    vec3 normalEye = normalize(fNormal);
    vec3 viewDirN  = normalize(vec3(0.0) - fPosEye.xyz);

    vec3 lampAdd = vec3(0.0);
    if (lampEnabled == 1) {
        lampAdd = computeLampContribution(normalEye, viewDirN, diffTex, specTex);
    }
    // ==========================

    vec3 litColor = min((ambient + diffuse) + specular + lampAdd, 1.0);
    vec4 finalColor = vec4(litColor, 1.0);

    // ===== APPLY FOG =====
    if (fogEnabled == 1) {
        float fogFactor = computeFogFactor();
        finalColor = mix(vec4(fogColor, 1.0), finalColor, fogFactor);
    }

    fColor = finalColor;
}
