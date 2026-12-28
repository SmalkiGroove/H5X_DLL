// H5X scene shader, "warm fantasy" look: ambient occlusion, bloom, color grading, sharpening, haze, light vignette.
// Applied to the 3D scene only, the interface is drawn after it.
//
// Edit and save this file while the game runs: it is reloaded within a second. Errors go to H5X_Shader.log and the
// previous version stays. F11 turns the effect on and off. Without this file the DLL uses its built-in copy.

// ---------------------------------------------------------------- settings

// Bloom: glow around the bright parts
#define BLOOM_THRESHOLD   0.38                       // brightness where the glow starts (0 - 1)
#define BLOOM_STRENGTH    1.00                       // 0 = none
#define BLOOM_TINT        float3(1.00, 0.84, 0.62)   // golden

// Ambient occlusion: soft shadows in corners and where things touch the ground. Needs the game's antialiasing off
#define AO_STRENGTH       1.00                       // 0 = none, 1 = strong
#define AO_RADIUS         0.055                      // size of the shadows, part of the screen height
#define AO_COLOR          float3(0.16, 0.11, 0.12)   // of the darkest shadows, warm

// Haze: strengthens the fog of the map, where it has one
#define HAZE              0.18                       // 0 = none
#define HAZE_TINT         float3(1.04, 1.00, 0.92)

// Sharpening
#define SHARPEN           0.22                       // 0 = none, 1 = strong

// Color grading
#define EXPOSURE          1.06
#define CONTRAST          0.16                       // 0 = none, 1 = strong
#define VIBRANCE          0.10                       // saturates the dull colors more than the vivid ones
#define SHADOW_TINT       float3(1.00, 0.97, 1.06)   // slightly blue shadows ...
#define MIDTONE_TINT      float3(1.10, 1.00, 0.88)
#define HIGHLIGHT_TINT    float3(1.08, 1.01, 0.88)   // ... and golden lights
#define GREEN_WARMTH      0.12                       // turns the cold greens of grass and trees towards gold
#define STRENGTH          1.00                       // of the whole color grading, 0 = original colors

// Scenes that are already bright (sunset, snow, desert) get less glow, gold and exposure
#define BRIGHT_FROM       0.10                       // average glow of the scene where this starts ...
#define BRIGHT_TO         0.30                       // ... and where it is complete
#define BRIGHT_LESS_GLOW  0.70                       // part of the glow removed there, 0 = never softer
#define BRIGHT_LESS_GOLD  0.65                       // part of the tints removed there

// Vignette: darker corners
#define VIGNETTE          0.20                       // 0 = none

// ---------------------------------------------------------------- inputs

sampler2D Source : register(s0);
sampler2D NearBloom : register(s1);
sampler2D WideBloom : register(s2);
float4 Sizes : register(c0);        // source pixel size, target size
sampler2D DepthBuffer : register(s3);
sampler2D Occlusion : register(s4);     // red: light left, green: distance
float4 Direction : register(c1);    // blur step
float4 Projection : register(c2);   // x scale, y scale, depth = z + w / distance
float4 View : register(c3);         // screen center, 1 when the depth can be used
float4 Fog : register(c4);          // visible part = x * distance + y
float4 FogColor : register(c5);

static const float3 LUMA = float3(0.299, 0.587, 0.114);

void FullscreenVS(float4 position : POSITION, float2 uv : TEXCOORD0,
                  out float4 out_position : POSITION, out float2 out_uv : TEXCOORD0)
{
    out_position = position;
    out_uv = uv;
}

// ---------------------------------------------------------------- bloom

float3 bright_part(float2 uv)
{
    float3 color = tex2D(Source, uv).rgb;
    // the brightest channel would make every saturated flag glow: mix it with the luminance
    float level = lerp(dot(color, LUMA), max(color.r, max(color.g, color.b)), 0.35);
    float amount = saturate((level - BLOOM_THRESHOLD) / (1.0 - BLOOM_THRESHOLD));
    return color * amount * amount * (3.0 - 2.0 * amount);
}

// 4 bilinear reads cover the 4x4 pixels of each target pixel: small highlights don't flicker
float4 BrightPS(float2 uv : TEXCOORD0) : COLOR
{
    float3 sum = bright_part(uv + Sizes.xy * float2(-1, -1)) + bright_part(uv + Sizes.xy * float2(1, -1))
               + bright_part(uv + Sizes.xy * float2(-1, 1)) + bright_part(uv + Sizes.xy * float2(1, 1));
    return float4(sum * 0.25, 1);
}

float4 DownsamplePS(float2 uv : TEXCOORD0) : COLOR
{
    float3 sum = tex2D(Source, uv + Sizes.xy * float2(-1, -1)).rgb + tex2D(Source, uv + Sizes.xy * float2(1, -1)).rgb
               + tex2D(Source, uv + Sizes.xy * float2(-1, 1)).rgb + tex2D(Source, uv + Sizes.xy * float2(1, 1)).rgb;
    return float4(sum * 0.25, 1);
}

// 13 pixel gaussian in 7 bilinear reads
float4 BlurPS(float2 uv : TEXCOORD0) : COLOR
{
    float3 sum = tex2D(Source, uv).rgb * 0.1621;
    sum += (tex2D(Source, uv + Direction.xy * 1.4584).rgb + tex2D(Source, uv - Direction.xy * 1.4584).rgb) * 0.2688;
    sum += (tex2D(Source, uv + Direction.xy * 3.4040).rgb + tex2D(Source, uv - Direction.xy * 3.4040).rgb) * 0.1198;
    sum += (tex2D(Source, uv + Direction.xy * 5.3518).rgb + tex2D(Source, uv - Direction.xy * 5.3518).rgb) * 0.0303;
    return float4(sum, 1);
}

// ---------------------------------------------------------------- depth

#define SKY 0.99999         // depth of the pixels where nothing was drawn

float distance_at(float2 uv)
{
    return Projection.w / (min(tex2Dlod(DepthBuffer, float4(uv, 0, 0)).r, SKY) - Projection.z);
}

// Position of a pixel from the camera. At its center: the half size passes fall on the pixel borders, where the depth
// could come from either side
float3 position_at(float2 uv)
{
    uv = (floor(uv / Sizes.xy + 0.25) + 0.5) * Sizes.xy;
    float away = distance_at(uv);
    float2 on_screen = float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    return float3((on_screen - View.xy) / Projection.xy * away, away);
}

float fog_at(float away)
{
    return 1.0 - saturate(Fog.x * away + Fog.y);
}

#define AO_SAMPLES 14

float4 OcclusionPS(float2 uv : TEXCOORD0) : COLOR
{
    float depth = tex2Dlod(DepthBuffer, float4(uv, 0, 0)).r;
    float3 here = position_at(uv);

    // the surface direction, from the neighbors on the nearest side: no false edges around the models
    float3 right = position_at(uv + float2(Sizes.x, 0)) - here, left = here - position_at(uv - float2(Sizes.x, 0));
    float3 down = position_at(uv + float2(0, Sizes.y)) - here, up = here - position_at(uv - float2(0, Sizes.y));
    float3 across = abs(right.z) < abs(left.z) ? right : left;
    float3 along = abs(down.z) < abs(up.z) ? down : up;
    float3 normal = normalize(cross(along, across));
    normal = dot(normal, here) > 0 ? -normal : normal;      // towards the camera

    // points on a spiral around the pixel, turned differently for each pixel: the blur removes the pattern
    float turn = frac(52.9829189 * frac(dot(floor(uv * Sizes.zw), float2(0.06711056, 0.00583715)))) * 6.2831853;
    float radius = AO_RADIUS * 2.0 / Projection.y * here.z;
    float hidden = 0;
    for (int i = 0; i < AO_SAMPLES; i++)
    {
        float part = (i + 0.5) / AO_SAMPLES;
        float angle = turn + i * 2.3999632;
        float2 offset = float2(cos(angle) * Projection.x / Projection.y, sin(angle)) * sqrt(part) * AO_RADIUS;
        float3 other = position_at(uv + offset) - here;
        float size = length(other) + 0.0001;
        // how high the point is above the surface, less for the far ones: a model doesn't darken what is far behind it
        hidden += saturate(dot(other, normal) / size - 0.12) * saturate(1.0 - size / (radius * 1.6));
    }
    float light = 1.0 - saturate(hidden / AO_SAMPLES * 8.0);
    return float4(depth >= SKY ? 1.0 : light, here.z, 0, 1);
}

float4 OcclusionBlurPS(float2 uv : TEXCOORD0) : COLOR
{
    float2 here = tex2D(Occlusion, uv).rg;
    float sum = here.r, weights = 1.0;
    for (int i = -4; i <= 4; i++)
    {
        float2 other = tex2D(Occlusion, uv + Direction.xy * i).rg;
        float weight = i == 0 ? 0.0 : exp(-i * i * 0.1) * saturate(1.0 - abs(other.g - here.g) / (here.g * 0.02));
        sum += other.r * weight;
        weights += weight;
    }
    return float4(sum / weights, here.g, 0, 1);
}

// The occlusion is computed at half size: takes the ones of the four nearest pixels at the same distance
float occlusion_at(float2 uv, float away)
{
    float sum = 0, weights = 0;
    for (int i = 0; i < 4; i++)
    {
        float2 other = tex2Dlod(Occlusion, float4(uv + Sizes.xy * (float2(i % 2, i / 2) * 2.0 - 1.0), 0, 0)).rg;
        float weight = 1.0 / (0.002 + abs(other.g - away) / away);
        sum += other.r * weight;
        weights += weight;
    }
    return sum / weights;
}

// ---------------------------------------------------------------- final image

// Raises the local contrast of the brightness, within the range of the neighbor pixels: no halos
float3 sharpened(float2 uv)
{
    float3 center = tex2D(Source, uv).rgb;
    float level = dot(center, LUMA);
    float up = dot(tex2D(Source, uv - float2(0, Sizes.y)).rgb, LUMA);
    float down = dot(tex2D(Source, uv + float2(0, Sizes.y)).rgb, LUMA);
    float left = dot(tex2D(Source, uv - float2(Sizes.x, 0)).rgb, LUMA);
    float right = dot(tex2D(Source, uv + float2(Sizes.x, 0)).rgb, LUMA);
    float lowest = min(level, min(min(up, down), min(left, right)));
    float highest = max(level, max(max(up, down), max(left, right)));
    // less where the contrast is already high (edges of models, branches on the sky)
    float amount = SHARPEN * (1.0 - saturate((highest - lowest) * 1.5));
    float target = level + (level * 4.0 - up - down - left - right) * amount;
    float margin = (highest - lowest) * 0.25;
    return saturate(center + clamp(target, lowest - margin, highest + margin) - level);
}

// 0 in a normal scene, 1 in a bright one: average of 16 points of the wide glow, the same for the whole screen
float scene_brightness()
{
    float sum = 0;
    for (int y = 0; y < 4; y++)
        for (int x = 0; x < 4; x++)
            sum += dot(tex2Dlod(WideBloom, float4((float2(x, y) + 0.5) * 0.25, 0, 0)).rgb, LUMA);
    return smoothstep(BRIGHT_FROM, BRIGHT_TO, sum / 16.0);
}

float3 graded(float3 color, float bright)
{
    color = saturate(color * lerp(EXPOSURE, 1.0, bright));
    color = lerp(color, color * color * (3.0 - 2.0 * color), CONTRAST);

    float level = dot(color, LUMA);
    float shadows = 1.0 - smoothstep(0.0, 0.45, level);
    float highlights = smoothstep(0.50, 1.0, level);
    float3 tint = lerp(lerp(MIDTONE_TINT, SHADOW_TINT, shadows), HIGHLIGHT_TINT, highlights);
    color *= lerp(tint, 1.0, bright * BRIGHT_LESS_GOLD);

    // what the green has over both other channels goes partly to the red
    float green = max(color.g - max(color.r, color.b), 0.0);
    color += float3(0.95, -0.25, 0.0) * green * GREEN_WARMTH * 2.0;

    level = dot(color, LUMA);
    float saturation = max(color.r, max(color.g, color.b)) - min(color.r, min(color.g, color.b));
    return lerp(level.xxx, color, 1.0 + VIBRANCE * (1.0 - saturate(saturation * 1.4)));
}

float4 CompositePS(float2 uv : TEXCOORD0) : COLOR
{
    float3 color = sharpened(uv);
    float haze = 0;
    if (View.z > 0)
    {
        float away = distance_at(uv);
        haze = fog_at(away);
        float light = lerp(1.0, occlusion_at(uv, away), AO_STRENGTH * (1.0 - haze));       // no shadow in the fog
        color *= lerp(AO_COLOR, 1.0, light);
        haze = tex2Dlod(DepthBuffer, float4(uv, 0, 0)).r >= SKY ? 0.0 : sqrt(haze) * HAZE;
        color = lerp(color, FogColor.rgb * HAZE_TINT, haze);
    }
    float bright = scene_brightness();
    color = lerp(color, graded(color, bright), STRENGTH);

    float3 glow = tex2D(NearBloom, uv).rgb * 0.55 + tex2D(WideBloom, uv).rgb * 0.75;
    glow = saturate(glow * lerp(BLOOM_TINT, 1.0, bright * BRIGHT_LESS_GOLD) * BLOOM_STRENGTH * (1.0 - bright * BRIGHT_LESS_GLOW));
    color = 1.0 - (1.0 - saturate(color)) * (1.0 - glow);       // never burns out

    float2 from_center = (uv - 0.5) * float2(1.0, 0.85);
    color *= 1.0 - VIGNETTE * smoothstep(0.18, 0.62, dot(from_center, from_center) * 1.6);

    // a little noise below one color step hides banding in the sky
    float noise = frac(52.9829189 * frac(dot(uv * Sizes.zw, float2(0.06711056, 0.00583715))));
    return float4(color + (noise - 0.5) / 255.0, 1);
}
