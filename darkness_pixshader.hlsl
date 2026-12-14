cbuffer DarknessBuffer : register(b2)
{
    float2 lightPos;
    float lightRadius;
    float lightSoftness;

    float darkness;
    float cornerRadius;
    float edgeSoftness;
    float noiseStrength;

    float2 roomCenter;
    float2 roomHalfSize;

    float time;
    float3 padding;
};

float RoundedRectangle(float2 p, float2 halfSize, float radius)
{
    float2 q = abs(p) - halfSize + radius;

    return length(max(q, 0.0f)) + min(max(q.x, q.y), 0.0f) - radius;
}

float Random(float2 p)
{
    return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453);
}

float Noise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);

    f = f * f * (3.0 - 2.0 * f);

    float a = Random(i);
    float b = Random(i + float2(1.0, 0.0));
    float c = Random(i + float2(0.0, 1.0));
    float d = Random(i + float2(1.0, 1.0));

    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}
float FogNoise(float2 p)
{
    float n = 0.0f;

    n += Noise(p * 0.005f) * 0.6f;
    n += Noise(p * 0.02f) * 0.3f;
    n += Noise(p * 0.08f) * 0.1f;
    return n;
}

float4 main(
    float4 position : SV_POSITION) : SV_TARGET
{
    float2 pixelPos = position.xy;
    
    float2 localPos = pixelPos - roomCenter;

    float2 movement1 = float2(time * 30.0f,time * 10.0f);
    float2 movement2 = float2(-time * 15.0f, time * 25.0f);

    float noise1 = FogNoise(localPos + movement1);
    float noise2 = FogNoise(localPos + movement2);

    float combinedNoise = noise1 * 0.6f + noise2 * 0.4f;
    
    float roundedDist = RoundedRectangle(localPos, roomHalfSize, cornerRadius);
    
    roundedDist += (combinedNoise * 2.0f - 1.0f) * noiseStrength;
    
    float roomAlpha = 1.0f - smoothstep(-edgeSoftness, edgeSoftness, roundedDist);
    
    //
    float2 lightLocalPos = pixelPos - lightPos;

    float lightNoise = FogNoise(lightLocalPos + float2(time * 4.0f, -time * 3.0f));
    
    float flicker = sin(time * 3.0f) * 5.0f + sin(time * 7.0f) * 2.0f;

    float animatedRadius = lightRadius + flicker;
    
    float distortedDist = length(lightLocalPos) + (lightNoise * 2.0f - 1.0f) * 12.0f;
    
    float lightAlpha = smoothstep(animatedRadius, animatedRadius + lightSoftness, distortedDist);
    

    //

    float finalAlpha =lightAlpha * roomAlpha * darkness;
    
    return float4(0.0f, 0.0f, 0.0f, saturate(finalAlpha));
}