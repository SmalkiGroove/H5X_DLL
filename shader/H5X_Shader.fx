// H5X scene shader, "warm fantasy" look: ambient occlusion, bloom, color grading, sharpening, haze, light shafts, a look
// for each terrain and town, light vignette.
// Applied to the 3D scene only, the interface is drawn after it.
//
// Edit and save this file while the game runs: it is reloaded within a second. Errors go to H5X_Shader.log and the
// previous version stays. F11 turns the effect on and off. Without this file the DLL uses its built-in copy.

// ---------------------------------------------------------------- settings

// Bloom: glow around the bright parts
#define BLOOM_THRESHOLD   0.38                       // brightness where the glow starts (0 - 1)
#define BLOOM_STRENGTH    1.00                       // 0 = none
#define BLOOM_TINT        float3(1.00, 0.84, 0.62)   // golden
#define BLOOM_LARGEST     0.30                       // most glow added to one place: more hides the detail of white creatures

// Ambient occlusion: soft shadows in corners and where things touch the ground. Needs the game's antialiasing off
#define AO_STRENGTH       1.00                       // 0 = none, 1 = strong
#define AO_RADIUS         0.055                      // size of the shadows, part of the screen height
#define AO_LARGEST        2.0                        // in the world (a map tile is 2)
#define AO_LARGEST_TOWN   1.1                        // towns are seen from far, with small buildings: no wide smears
#define AO_BRIGHT         0.75                       // how much less on white surfaces, such as snow
#define AO_COLOR          float3(0.16, 0.11, 0.12)   // of the darkest shadows, warm

// Haze: strengthens the fog of the map, where it has one
#define HAZE              0.18                       // 0 = none
#define HAZE_TINT         float3(1.04, 1.00, 0.92)

// Light shafts: sunlight falling through the air, and brighter spots where it reaches the ground. They come from the side
// of the sun, but always lean across the view: the camera often looks the same way as the sun, which would hide them
#define SHAFTS            0.00                       // 0 = none, on every map and battlefield
#define SHAFT_HEIGHT      16.0                       // where they start above the ground (a map tile is 2)
#define SHAFT_SPACING     13.0                       // between them; the width follows
#define SHAFT_SPOTS       0.35                       // light added on the ground where they land
#define SHAFT_TINT        float3(1.00, 0.90, 0.70)   // on top of the color of the sun

// Shadows of clouds drifting slowly over the surface of the maps, all in one direction. Not underground, in battle nor in
// the towns
#define CLOUDS            0.34                       // how dark, 0 = none
#define CLOUD_SIZE        11.0                       // in the world (a map tile is 2)
#define CLOUD_COVER       0.60                       // part of the land under them
#define CLOUD_SPEED       0.80                       // each second
#define CLOUD_TINT        float3(1.00, 0.94, 0.80)   // light they take away: the warm one of the sun, the shade is cooler
#define CLOUD_GAPS        0.04                       // light added between them

// Weather of the maps and battlefields. Not underground nor in the towns. Rain comes in showers, the rest gets weaker and
// stronger
#define WEATHER           1.00                       // strength, 0 = none
#define WEATHER_SHOWERS   0.35                       // part of the time when it rains, 1 = always
// How much of each: { rain, snow, blown sand, ash }, same order as LOOKS
static const float4 WEATHERS[18] = {
    float4(0.0, 0.0, 0.0, 0.0),    // menus
    float4(1.0, 0.0, 0.0, 0.0),    // grass
    float4(0.8, 0.0, 0.0, 0.0),    // dirt (Necropolis)
    float4(0.0, 0.0, 1.0, 0.0),    // sand
    float4(0.0, 1.0, 0.0, 0.0),    // snow
    float4(0.0, 0.0, 0.0, 1.0),    // lava
    float4(0.0, 0.0, 0.0, 0.0),    // subterranean
    float4(0.0, 0.0, 0.0, 0.0),    // dwarven mines
    float4(0.0, 0.0, 0.6, 0.0),    // taiga (orcs)
    float4(0.0, 0.0, 0.6, 0.0),    // wasteland
    float4(0.0, 0.0, 0.0, 0.0),    // towns
    float4(0.0, 0.0, 0.0, 0.0),
    float4(0.0, 0.0, 0.0, 0.0),
    float4(0.0, 0.0, 0.0, 0.0),
    float4(0.0, 0.0, 0.0, 0.0),
    float4(0.0, 0.0, 0.0, 0.0),
    float4(0.0, 0.0, 0.0, 0.0),
    float4(0.0, 0.0, 0.0, 0.0),
};

// The look of each place, on top of the settings above: { mid and light tones, how much of the golden tints it keeps },
// { shadows, saturation }, { color of the distant haze, amount }, { exposure, contrast to add, glow, mist }.
// Where several terrains are visible, their looks are mixed
#define PLACE_LOOKS       1.00                       // 0 = the same look everywhere
static const float4 LOOKS[18][4] = {
    // menus and other screens
    { float4(1.00, 1.00, 1.00, 1.00), float4(1.00, 1.00, 1.00, 1.00), float4(0.90, 0.85, 0.75, 0.00), float4(1.00, 0.00, 1.00, 0.00) },
    // terrains: grass
    { float4(0.97, 0.98, 0.97, 0.20), float4(1.02, 1.01, 1.02, 0.94), float4(0.88, 0.88, 0.82, 0.07), float4(0.97, -0.05, 0.70, 0.00) },
    // dirt (Necropolis lands): cold and misty
    { float4(0.90, 0.98, 0.94, 0.15), float4(0.88, 1.00, 1.04, 0.78), float4(0.46, 0.51, 0.48, 0.28), float4(1.10, 0.03, 0.80, 0.25) },
    // sand
    { float4(1.09, 1.02, 0.84, 1.00), float4(1.09, 0.96, 0.86, 1.00), float4(1.00, 0.86, 0.62, 0.28), float4(1.03, 0.03, 1.10, 0.00) },
    // snow: bleak, under a white sky
    { float4(0.88, 0.94, 0.97, 0.00), float4(0.90, 0.97, 1.06, 0.70), float4(0.68, 0.73, 0.78, 0.26), float4(1.00, 0.04, 0.70, 0.14) },
    // lava
    { float4(1.13, 0.96, 0.86, 0.80), float4(1.20, 0.86, 0.82, 1.08), float4(0.62, 0.22, 0.10, 0.28), float4(0.98, 0.11, 1.35, 0.00) },
    // subterranean
    { float4(0.91, 0.96, 1.14, 0.35), float4(0.86, 0.91, 1.27, 0.94), float4(0.20, 0.22, 0.38, 0.31), float4(1.00, 0.06, 1.20, 0.00) },
    // dwarven mines
    { float4(1.11, 1.00, 0.82, 1.00), float4(0.93, 0.91, 1.16, 1.04), float4(0.42, 0.26, 0.14, 0.22), float4(1.00, 0.07, 1.25, 0.00) },
    // taiga (orc lands): dusty
    { float4(1.03, 0.97, 0.86, 0.60), float4(1.02, 0.96, 0.92, 0.84), float4(0.58, 0.50, 0.39, 0.24), float4(1.13, 0.04, 0.85, 0.20) },
    // wasteland
    { float4(1.03, 0.97, 0.86, 0.60), float4(1.02, 0.96, 0.92, 0.84), float4(0.58, 0.50, 0.39, 0.24), float4(1.13, 0.04, 0.85, 0.20) },
    // towns: Haven
    { float4(1.04, 1.00, 0.95, 1.00), float4(1.00, 0.98, 1.04, 1.03), float4(0.90, 0.85, 0.75, 0.00), float4(1.00, 0.00, 1.05, 0.00) },
    // Preserve
    { float4(0.96, 1.05, 0.93, 0.70), float4(0.89, 1.04, 1.04, 1.08), float4(0.90, 0.85, 0.75, 0.00), float4(1.02, 0.03, 1.15, 0.00) },
    // Academy
    { float4(1.05, 1.00, 0.93, 0.90), float4(0.95, 0.98, 1.13, 1.03), float4(0.90, 0.85, 0.75, 0.00), float4(1.02, 0.00, 1.10, 0.00) },
    // Dungeon
    { float4(1.00, 0.93, 1.13, 0.20), float4(0.96, 0.87, 1.23, 1.08), float4(0.90, 0.85, 0.75, 0.00), float4(1.02, 0.03, 1.30, 0.00) },
    // Necropolis
    { float4(0.89, 1.07, 0.95, 0.10), float4(0.86, 1.04, 1.05, 0.79), float4(0.90, 0.85, 0.75, 0.00), float4(1.00, 0.08, 1.00, 0.00) },
    // Inferno
    { float4(1.06, 0.99, 0.88, 0.60), float4(1.05, 0.92, 0.95, 1.00), float4(0.90, 0.85, 0.75, 0.00), float4(0.99, 0.08, 1.30, 0.00) },
    // Fortress
    { float4(1.07, 1.00, 0.89, 0.80), float4(0.89, 0.95, 1.16, 1.00), float4(0.90, 0.85, 0.75, 0.00), float4(1.00, 0.06, 1.20, 0.00) },
    // Stronghold
    { float4(1.09, 1.00, 0.87, 1.00), float4(1.05, 0.96, 0.91, 0.97), float4(0.90, 0.85, 0.75, 0.00), float4(1.00, 0.04, 1.00, 0.00) },
};

// Edge smoothing (replaces the antialiasing of the game, which turns the contact shadows off)
#define EDGE_SMOOTHING    0.75                       // of the single pixels and thin lines, 0 = no smoothing at all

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
#define LIGHT_DETAIL      0.00                       // brings out the lines on white feathers, cloth, snow, 0 = none
#define STRENGTH          1.00                       // of the whole color grading, 0 = original colors

// Scenes that are already bright (sunset, snow, desert) get less glow, gold and exposure
#define BRIGHT_FROM       0.10                       // average glow of the scene where this starts ...
#define BRIGHT_TO         0.30                       // ... and where it is complete
#define BRIGHT_LESS_GLOW  0.70                       // part of the glow removed there, 0 = never softer
#define BRIGHT_LESS_GOLD  0.65                       // part of the tints removed there

// Fire, smoke and spells
#define EFFECTS           1         // 0 = as drawn by the game
#define EFFECT_SOFT       0.20      // distance before the ground or a model where they start to fade (a map tile is 2)
#define EFFECT_FIRE       1.00      // brightness of the flames: higher = whiter heart
#define EFFECT_POWER      1.70      // of the magic
#define EFFECT_CONTRAST   1.30      // between their weak and strong parts
#define EFFECT_COLOR      1.60      // of the magic: higher = deeper colors, only pale in the heart
#define EFFECT_LIGHT      0.25      // light received by what is around
#define EFFECT_SMOOTH     5.0       // the grain behind the light of fire and spells is smoothed over so many pixels
#define EFFECT_VEIL       0.70      // how much strong magic hides what is behind, 0 = the ground shows through
#define EFFECT_CALM       0.80      // light of the spells on the ground made softer and less colored, 0 = as in the game
#define EFFECT_RAW        1.00      // pure greens and violets made less raw, 0 = as drawn by the game

// The game cuts everything above white: white feathers, snow, sunlit stone. We get it whole, and compress the tones from
// this one up instead. Lower = more detail in the light parts, but a duller image (0.30 to 0.90)
#define LIGHT_FROM        0.70
#define LIGHT_AREA        14.0      // pixels: size of the areas lowered together
#define LIGHT_CONTRAST    1.00      // strengthens the drawing inside them, 0 = as the game draws it
#define LIGHT_WHITENESS   0.70      // 0 = full color of the light, 1 = white

// Vignette: darker corners
#define VIGNETTE          0.20                       // 0 = none

// Ground of the maps and battlefields. The game draws it as a flat photograph, repeated. Not available with the
// antialiasing of the game
#define GROUND            1.00                       // of everything below, 0 = as the game draws it
#define GROUND_RELIEF     1.00                       // hollows in the shade, tops of the grass and stones in the light
#define GROUND_SUN        0.30                       // part of the relief lit from the side of the sun
#define GROUND_GRAIN      0.18                       // finer detail when seen from near, where the texture is blurred
#define GROUND_VARIATION  0.25                       // lighter and darker areas, which hide the repetition

// Models: creatures, heroes, buildings, trees. The game draws them as painted paper, lit by vertex. Not available with the
// antialiasing of the game
#define MODEL             1.00                       // 0 = as the game draws them
#define MODEL_RELIEF      1.00                       // light on the bumps of the texture
#define MODEL_DEPTH       0.050                      // height of these bumps, in the world (a map tile is 2)
#define MODEL_SHINE       1.00                       // highlights of the sun
#define MODEL_METAL       0.80                       // sky and ground reflected by what looks like metal
#define MODEL_EDGE        0.25                       // light of the sky on the outlines

// Materials of the models. H5X_Materials.txt gives one to each texture (written by gen_materials.py from materials.txt).
// relief, shine: strength. sharp: size of the highlight, the higher the smaller. sky: reflection of the sky.
// edge: light of the sky on the outlines. soft: light passing through, around the limit of the shadow
//                         relief shine sharp sky   edge  soft
#define MATERIAL_CLOTH      0.80, 0.03,  4,  0.00, 1.60, 0.10
#define MATERIAL_LEATHER    1.00, 0.40, 14,  0.15, 1.00, 0.10
#define MATERIAL_SKIN       0.50, 0.16, 16,  0.06, 1.00, 1.00
#define MATERIAL_SCALES     1.50, 1.80, 24,  0.80, 1.50, 0.00
#define MATERIAL_FUR        1.10, 0.12,  7,  0.00, 2.20, 0.25
#define MATERIAL_BONE       1.20, 0.35, 18,  0.12, 0.80, 0.00
#define MATERIAL_WOOD       1.20, 0.10, 10,  0.03, 0.80, 0.00
#define MATERIAL_STONE      1.20, 0.07,  8,  0.03, 0.80, 0.00
#define MATERIAL_CRYSTAL    0.60, 1.80, 60,  1.00, 2.40, 0.60
#define MATERIAL_ICE        0.80, 0.60, 40,  0.40, 1.20, 0.30
#define MATERIAL_LEAVES     0.60, 0.12, 12,  0.05, 0.80, 0.60
#define MATERIAL_METAL      1.00, 0.10, 10,  0.20, 1.00, 0.00     // under the metal effect (MODEL_METAL)

// Water of the maps, battlefields and towns. The game draws a transparent picture that moves. Not available with the
// antialiasing of the game
#define WATER             1.00                       // 0 = as the game draws it
#define WATER_CLEAR       float3(1.10, 0.48, 0.32)   // how fast red, green and blue disappear with the depth: more = darker bottom
#define WATER_COLOR       float3(0.014, 0.085, 0.170)// of deep water
#define WATER_WAVES       1.00                       // height of the waves
#define WATER_BEND        0.45                       // how much they move what is seen through them
#define WATER_SKY         0.75                       // reflection of the sky, or of the shores on the maps where the game draws them
#define WATER_SPARKLE     1.00                       // sunlight on the waves
#define WATER_LINES       0.55                       // light moving on the bottom
#define WATER_FOAM        0.75                       // along the shores

// Bog of the maps: the game draws a thin film on the ground. Not available with the antialiasing of the game
#define BOG               1.00                       // 0 = as the game draws it
#define BOG_COLOR         float3(0.095, 0.095, 0.050)// of the mud
#define BOG_SCUM          float3(0.230, 0.270, 0.095)// of the green patches on it

// Lava of the maps and battlefields: the game draws a moving picture. Not available with the antialiasing of the game
#define LAVA              1.00                       // 0 = as the game draws it
#define LAVA_SPEED        1.00                       // of the flow
#define LAVA_CRUST        0.52                       // part covered by the dark crust: 0 = none, 1 = only thin cracks are left
#define LAVA_GLOW         1.00                       // light of the cracks
#define LAVA_IN_TOWN      0                          // 1 = crust on the lake of the Fortress town too, 0 = liquid, as the game draws it
#define LAVA_TOWN         2.20                       // size of the plates in the lake of the Fortress town, seen from far
#define LAVA_TOWN_FOG     0.25                       // part of the orange fog of this town that covers it: all of it hides the crust
#define LAVA_TOWN_PIT     1.00                       // light of this fog on the rocks and buildings around, 1 = as in the game

// Cast shadows of the maps, battlefields and towns: sharp where the object touches the ground, softer further away. The
// game draws them with a sharp edge. Not available with the antialiasing of the game
#define SHADOW_SOFT       1.00                       // width of the soft edge, 0 = as the game draws it
#define SHADOW_SOFT_LARGEST 0.45                     // its largest width, in the world (a map tile is 2)

// Read when the game starts only. They replace the settings of the game, 0 = keeps its own
#define TEXTURE_FILTER    16                         // sharpness of the ground and models seen at an angle: 2, 4, 8 or 16
#define SHADOW_SIZE       2048                       // detail of the cast shadows: 1024 or 2048 (4096 loses the ones of buildings)

// ---------------------------------------------------------------- cast shadows

#if defined(GROUND_SHADER) || defined(MODEL_SHADER) || defined(WATER_SHADER) || defined(SHADOW_SHADER)

float4 ShadowScale : register(c28);     // xy: of the world in the image of the shadows. z: of its heights in the world, w: of its heights in width

float4 ShadowAround : register(c29);    // two directions where it is read. Not written here: too many constants for some shaders

// Four points around `uv`, at a quarter of a turn from each other. Which ones are in the light of the sun, and the light there
// slope: of the surface, along the first point and the second. above: sum and number of the heights over the surface
float lit_around(sampler2D image, float2 uv, float height, float2 slope, float2 at, inout float2 above)
{
    float2 first = at * ShadowScale.xy, second = float2(-at.y, at.x) * ShadowScale.xy;
    float4 a = tex2D(image, uv + first), b = tex2D(image, uv - first);
    float4 c = tex2D(image, uv + second), d = tex2D(image, uv - second);
    float2 rise = float2(dot(slope, at), dot(slope, float2(-at.y, at.x)));
    float4 higher = float4(a.a, b.a, c.a, d.a) - height - max(float4(rise.x, -rise.x, rise.y, -rise.y), 0.0);
    float4 shaded = higher > 0.0 ? 1.0 : 0.0;
    above += float2(dot(higher, shaded), dot(shaded, 1.0));
    return dot(float4(a.r, b.r, c.r, d.r), 1.0 - shaded);
}

// A shader can only hold 32 constants, numbers written here included, and the one of the models is full: hence a few turns.
// Replaces the read of the image of the shadows, seen from the sun: in alpha the height of what is there, in rgb the light
// that goes through. The game compares one height; here, those around, further when what casts the shadow is far.
// Returns the light received. The test of the shader of the game is taken out (soften_shadows)
float4 soft_shadow(sampler2D image, float2 uv, float height)
{
    // the surface itself may be higher on one side: its slope in the image
    float3 across = ddx(float3(uv, height)), along = ddy(float3(uv, height));
    float area = across.x * along.y - across.y * along.x;
    float2 slope = float2(along.y * across.z - across.y * along.z, across.x * along.z - along.x * across.z);
    slope *= ShadowScale.xy * area / (area * area + 1e-17);                 // for one unit of the world
    slope *= min(1.0, 2.0 / (ShadowScale.z * length(slope) + 0.004));
    height = saturate(height) + 0.004;

    const float2 middle = ShadowAround.xy, far = ShadowAround.zw;
    float2 above = float2(0.0, 0.004);
    lit_around(image, uv, height, slope, far * 0.7 * SHADOW_SOFT_LARGEST, above);
    float size = clamp(above.x / above.y * ShadowScale.w, 0.035, SHADOW_SOFT_LARGEST);

    float light = lit_around(image, uv, height, slope, middle * size, above)
                + lit_around(image, uv, height, slope, far.yx * 0.8 * size, above)
                + lit_around(image, uv, height, slope, far * size, above);
    return float4(light.xxx / 12.0, 0.0);
}

#endif

// ---------------------------------------------------------------- ground

#ifdef GROUND_SHADER            // compiled with the shader of the game that draws the terrain, which calls `ground`

float4 GroundSun : register(c20);       // xy: side of the sun, along the texture
float4 GroundSize : register(c21);      // of a texel, of the texture in texels

float ground_height(float3 color) { return dot(color, float3(0.35, 0.50, 0.15)); }

sampler2D Noise : register(s3);         // 256 x 256 random values, repeated

// Between 0 and 1, 0.5 on average. The filter of the texture mixes the values of the four corners of a cell: when each cell
// computes them, the roundings make neighbors disagree and the edges of the cells show, as squares on the ground
float smooth_noise(float2 at)
{
    float2 cell = floor(at), inside = at - cell;
    inside *= inside * (3.0 - 2.0 * inside);
    return tex2D(Noise, (cell + 0.5 + inside) / 256.0).r;
}

// The color of the texture of a layer
// uv: starts again with each block of the terrain, by whole textures. place: on the map (a tile is 2)
float4 ground(sampler2D image, float2 uv, float2 place)
{
    float4 color = tex2D(image, uv);
    float level = max(ground_height(tex2Dbias(image, float4(uv, 0, 3.5)).rgb), 0.02);
    float2 across = ddx(uv) * GroundSize.zw, along = ddy(uv) * GroundSize.zw;
    float texels = sqrt(max(dot(across, across), dot(along, along)));      // in a pixel: under 1, the texture is enlarged

    // light tones are higher: the hollows between the blades of grass or the stones are in the shade, the tops catch the
    // light. This looks right from every side
    float height = ground_height(color.rgb), smooth_height = ground_height(tex2Dbias(image, float4(uv, 0, 1.5)).rgb);
    float hollow = ((height - smooth_height) * 0.8 + (smooth_height - level) * 1.2) / level;
    hollow *= hollow < 0.0 ? 1.0 : 0.6;
    // and a little light from the side of the sun: lit from below, more would turn the stones into holes
    float2 step = GroundSun.xy * GroundSize.xy * max(texels, 1.0) * 1.5;
    float side = (ground_height(tex2Dbias(image, float4(uv - step, 0, 0.7)).rgb)
                - ground_height(tex2Dbias(image, float4(uv + step, 0, 0.7)).rgb)) / level;
    float relief = clamp((hollow + side * GROUND_SUN) * GROUND_RELIEF, -0.60, 0.60);

    // finer than the texels. Not made from the texture itself: a paved floor would get small paving stones in the large ones
    float2 texel = frac(uv) * GroundSize.zw;
    float grain = smooth_noise(float2(texel.x * 0.8 - texel.y * 0.6, texel.x * 0.6 + texel.y * 0.8) * 0.9)
                + smooth_noise(texel * 1.9 + 7.0) - 1.0;
    grain *= GROUND_GRAIN * saturate(1.5 - texels);

    // lighter and darker areas. The noise is made of cells: turned along the sides of the map, or alone, they show as squares
    float area = smooth_noise(float2(place.x * 0.80 - place.y * 0.60, place.x * 0.60 + place.y * 0.80) / 7.0 + 3.0) * 0.40
               + smooth_noise(float2(place.x * 0.94 + place.y * 0.34, place.y * 0.94 - place.x * 0.34) / 5.2 + 5.0) * 0.35
               + smooth_noise(float2(place.x * 0.50 - place.y * 0.87, place.x * 0.87 + place.y * 0.50) / 3.9 + 9.0) * 0.25 - 0.5;

    float3 result = color.rgb * (1.0 + relief) * (1.0 + clamp(grain, -0.5, 0.6)) * (1.0 + area * GROUND_VARIATION);
    return float4(lerp(color.rgb, result, GROUND), color.a);
}

// The lights of the spells are added to the ones of the place, even in the shade, where little comes otherwise. So strong,
// they bring out the grain of the ground and stain it with a raw color. The light of a fire (red) is changed less
float4 ground_lit(float4 color, float3 shade)
{
    float light = max(shade.r, max(shade.g, shade.b));
    float spell = smoothstep(0.35, 0.80, light) * clamp(1.0 - (shade.r - max(shade.g, shade.b)) / max(light, 0.01) * 4.0, 0.45, 1.0) * EFFECT_CALM;
    color.rgb /= lerp(1.0, max(shade / max(light, 0.01), 0.25), spell);
    color.rgb *= pow(max(max(color.r, max(color.g, color.b)), 0.02) / 0.42, -0.75 * spell);
    return color;
}

#elif defined(MODEL_SHADER)     // compiled with the shaders of the game that draw the models, which end with `model`

float4 Camera : register(c20);          // in the world
float4 ToSun : register(c21);
float4 Material[2] : register(c22);     // relief, shine, sharp, sky | edge, soft
float4 SkinMaterial[2] : register(c24);
float4 Parts : register(c26);           // what the texture may hold: metal, gold, skin. w: least part of metal,
                                        // -1: horse, see below

// Never quite black: the light received is found by dividing by it
float4 model_color(sampler2D image, float2 uv)
{
    float4 color = tex2D(image, uv);
    return float4(max(color.rgb, 0.008), color.a);
}

float model_height(sampler2D image, float2 uv) { return dot(tex2Dbias(image, float4(uv, 0, 0.6)).rgb, float3(0.35, 0.50, 0.15)); }

// Part of metal and of skin in the texture of a creature, guessed from the color as the game does not tell. Metal: gray
// without warmth (steel; feathers and bones are warmer), or golden. Skin: orange, but not much
float2 parts_of(float3 color, float2 uv)
{
    float high = max(color.r, max(color.g, color.b)), low = min(color.r, min(color.g, color.b));
    float saturation = (high - low) / max(high, 0.02), yellow = color.g / max(color.r, 0.02);
    float steel = saturate(1.6 - saturation * 5.0 - max(color.r - color.b, 0.0) * 9.0) * saturate((0.95 - high) * 5.0);
    float gold = saturate((saturation - 0.35) * 4.0) * saturate((yellow - 0.68) * 10.0) * saturate((color.r - color.b) * 3.0) * step(color.g, color.r);
    float skin = saturate((saturation - 0.18) * 8.0) * saturate((0.62 - saturation) * 8.0) * saturate((yellow - 0.52) * 12.0)
               * saturate((0.86 - yellow) * 12.0) * saturate((high - 0.35) * 5.0) * step(color.b, color.g) * Parts.z;
    float metal = max(saturate(max(steel * Parts.x, gold * Parts.y) * saturate((high - 0.08) * 6.0)), Parts.w);
    // the horses of the knights share one image layout: coat and tail at the bottom right, as gray as their armor
    float2 at = frac(uv);
    float coat = max(step(0.50, at.x) * step(0.38, at.y), step(0.33, at.x) * step(0.82, at.y)) * step(at.x, 0.95);
    metal *= 1.0 - coat * step(Parts.w, -0.5);
    return float2(metal * (1.0 - skin), skin);
}

// lit: the color given by the shader of the game. normal: packed, place: both in the world
// 1 for the models that the game lights evenly, whatever their side: their picture is their light. Only where they are
// opaque: added to the alpha, it would show the parts cut out of the leaves
float own_light(float3 shade, float3 sun, float4 lit)
{
    float3 received = shade + sun;
    float uneven = max(abs(received.r - received.g), abs(received.g - received.b)) / max(received.g, 0.001);
    return step(uneven, 0.02) * smoothstep(0.30, 0.60, max(lit.r, max(lit.g, lit.b))) * step(0.9, lit.a);
}

float3 model(sampler2D image, float2 uv, float3 lit, float3 normal, float3 place)
{
    float3 color = model_color(image, uv).rgb;
    float3 light = min(lit / color, 4.0);                                  // received here, shadows included
    float3 smooth_normal = normalize(normal * 2.00787 - 1.00787);

    // bumps: light tones are higher. Slope of the height along the surface, whatever the texture mapping
    float3 across = ddx(place), along = ddy(place);
    float height = model_height(image, uv);
    float slope_x = (model_height(image, uv + ddx(uv)) - height) * MODEL_DEPTH;
    float slope_y = (model_height(image, uv + ddy(uv)) - height) * MODEL_DEPTH;
    float3 side_x = cross(along, smooth_normal), side_y = cross(smooth_normal, across);
    float area = dot(across, side_x);
    float3 slope = (slope_x * side_x + slope_y * side_y) * area / (area * area + 1e-14);
    slope /= max(1.0, length(slope));
    float3 bumped = normalize(smooth_normal - slope);

    float2 parts = parts_of(color, uv);
    float metal = parts.x;
    float4 look = lerp(Material[0], SkinMaterial[0], parts.y);              // relief, shine, sharp, sky
    float2 border = lerp(Material[1].xy, SkinMaterial[1].xy, parts.y);      // edge, soft

    float3 to_eye = normalize(Camera.xyz - place), middle = normalize(to_eye + ToSun.xyz);
    float sun = saturate(dot(light, 0.33) - 0.25);
    float relief = dot(bumped - smooth_normal, ToSun.xyz) * 0.7 + dot(bumped - smooth_normal, to_eye) * 0.3;
    float3 result = lit * (1.0 + clamp(relief * look.x * MODEL_RELIEF, -0.45, 0.6));

    // light passing through, redder: around the limit of the shadow
    float limit = saturate(1.0 - abs(dot(smooth_normal, ToSun.xyz) - 0.1) * 1.8);
    result += lit * limit * border.y * float3(0.30, 0.13, 0.06);

    float edge = 1.0 - saturate(dot(smooth_normal, to_eye));
    float3 mirror = reflect(-to_eye, bumped);
    float up = smoothstep(-0.10, 0.55, mirror.z);
    float3 around = lerp(float3(0.66, 0.61, 0.57), float3(1.55, 1.75, 2.05), up);
    around += float3(2.2, 1.9, 1.4) * pow(saturate(dot(mirror, ToSun.xyz)), 6.0) * sun;     // the bright sky around the sun
    result *= lerp(1.0, around, metal * MODEL_METAL);
    // the sky on the rest: comes slowly, else it shows as patches, and keeps part of the color of the skin, else dark red turns purple
    float open = mirror.z * 0.5 + 0.5;
    result += light * open * open * look.w * (1.0 - metal) * (0.05 + 0.30 * edge * edge) * float3(0.80, 0.95, 1.20)
            * lerp(1.0, color / max(color.r, max(color.g, color.b)), 0.7) * MODEL_SHINE;

    float facing = saturate(dot(bumped, middle));
    float shine = pow(facing, 45.0) * metal * 4.0 + pow(facing, look.z) * look.y * (1.0 - metal);
    result += shine * MODEL_SHINE * sun * light * lerp(0.5, color, 0.6);
    result += edge * edge * edge * border.x * MODEL_EDGE * saturate(smooth_normal.z + 0.4) * light * lerp(0.15, color, 0.7) * float3(0.80, 0.95, 1.20);
    return max(result, 0.0);
}

#elif defined(SHADOW_SHADER)    // compiled with the other shaders of the game that receive shadows

#elif defined(EFFECT_SHADER)    // fire, smoke and spells: also draws their light in an image of its own, added up without limit

struct Effect { float4 scene : COLOR0, light : COLOR1; };

// Pure green and violet look like lamps: the green turns to the yellow of poison, both get darker
float3 calm(float3 color)
{
    float most = max(color.r, max(color.g, color.b));
    float green = saturate((color.g - max(color.r, color.b)) / max(most, 0.001));
    float violet = saturate((min(color.r * 1.6, color.b) - color.g) / max(most, 0.001));
    green = smoothstep(0.0, 0.7, green) * EFFECT_RAW;
    violet = smoothstep(0.1, 0.9, violet) * EFFECT_RAW;
    color.rgb += most * (green * float3(lerp(0.30, 0.0, saturate(color.r / max(most, 0.001) * 1.5)), -0.42, 0.14) + violet * float3(0.04, 0.24, -0.34));
    return color;
}

// A model that only adds its color, multiplied by its alpha
Effect effect_light(float4 color)
{
    color.rgb = calm(color.rgb);
    Effect result = { color, color };
    return result;
}

// A transparent model: beams, spheres and veils of light. Only what is lighter than white is light, the rest is a color like
// any other. The part of the scene it hides also hides the light behind
Effect effect_veil(float4 color)
{
    color.rgb = calm(color.rgb);
    float shines = smoothstep(0.90, 1.50, max(color.r, max(color.g, color.b)));
    Effect result = { color, float4(color.rgb * shines, color.a) };
    return result;
}

sampler2D Particles : register(s0);
sampler2D SceneDepth : register(s3);
float4 ToScreen[3] : register(c20);     // rows of the camera of the game: x, y, distance
float4 DepthReading : register(c23);    // xy: depth = x + y / distance. zw: size of a pixel

// The particles, whose color is already multiplied by their alpha: 0 for the ones that only add light
Effect ParticlePS(float4 tint : COLOR0, float4 seen : COLOR1, float2 uv : TEXCOORD0, float4 place : TEXCOORD5)
{
    float4 color = tex2D(Particles, uv) * tint * seen.w;

    // fades just before what is behind, except the pictures laid on the ground
    float4 at = float4(place.xyz, 1.0);
    float away = dot(ToScreen[2], at);
    float2 screen = float2(dot(ToScreen[0], at), -dot(ToScreen[1], at)) / away * 0.5 + 0.5 + DepthReading.zw * 0.5;
    float behind = DepthReading.y / (min(tex2D(SceneDepth, screen).r, 0.99999) - DepthReading.x);
    float3 side = normalize(cross(ddx(place.xyz), ddy(place.xyz)));
    float faces = smoothstep(0.80, 0.95, abs(dot(side, normalize(ToScreen[2].xyz))));
    color *= lerp(1.0, smoothstep(0.0, 1.0, (behind - away) / EFFECT_SOFT), faces);

    color.rgb = calm(color.rgb);

    // smoke is not light
    float most = max(color.r, max(color.g, color.b));
    float shines = saturate((most - color.a) / max(most, 0.001) * 1.5);
    Effect result = { color, float4(color.rgb * shines, color.a) };
    return result;
}

#elif defined(WATER_SHADER)

float4 WaterDepth : register(c20);      // depth = x + y / distance; z: time, seconds; w: 1 when the game draws reflections
float4 WaterScreen : register(c21);     // size of a pixel; z: 1 in a town
float4 WaterCamera : register(c22);     // in the world
float4 WaterFog : register(c23);        // its color
float4 WaterSun : register(c24);        // to the sun
float4 WaterView : register(c25);       // where the camera looks

// Constants of the game
float4 GameZero : register(c0);
float4 GameOne : register(c1);
float4 GameCamera[4] : register(c10);
float4 GameFog : register(c19);
float4 GameShadow[3] : register(c24);   // height, y, x in the image of the shadows
float4 GameShadowSize : register(c27);
float4 GameExplored : register(c30);

struct WaterPoint
{
    float4 on_screen : TEXCOORD0;
    float3 place : TEXCOORD1;           // in the world
    float3 shadow : TEXCOORD2;
    float4 sunlit : TEXCOORD3;          // light received in the sun; w: 0 where the map is not explored
    float4 shaded : TEXCOORD4;          // light received in the shade; w: visible part through the fog
};

void WaterVS(float4 position : POSITION, float4 shade : TANGENT0, float4 sun : TANGENT1,
             out float4 out_position : POSITION, out WaterPoint result)
{
    position.w = 1.0;
    float4 at = float4(dot(position, GameCamera[0]), dot(position, GameCamera[1]), dot(position, GameCamera[2]), dot(position, GameCamera[3]));
    out_position = at;
    result.on_screen = at;
    result.place = position.xyz;
    result.shadow = float3(float2(dot(position, GameShadow[2]), dot(position, GameShadow[1])) * GameShadowSize.xy + GameShadowSize.zw, dot(position, GameShadow[0]));
    float explored = shade.w * GameExplored.y + sun.w * GameExplored.x;
    result.sunlit = float4(sun.rgb, explored);
    float clear = max(min(at.w * GameFog.x + GameFog.y, position.z * GameFog.z + GameFog.w), GameZero.x);
    result.shaded = float4(shade.rgb, saturate(clear + 1.0 - explored));
}

sampler2D Waves : register(s0);         // slope, height, lines
sampler2D CastShadows : register(s1);
sampler2D Below : register(s2);         // the scene without the water
sampler2D Bottom : register(s3);        // its depth
sampler2D Mirrored : register(s4);      // reflections drawn by the game

// 1 in the shadow
float shadow_at(float3 at)
{
#if SHADOW_ON
    return 1.0 - soft_shadow(CastShadows, at.xy, at.z).r;
#else
    float4 cast = tex2D(CastShadows, at.xy);
    return cast.a - saturate(at.z) > 0.004 ? 1.0 : 1.0 - cast.r;                    // what casts it is higher
#endif
}

// Place in the world of what is seen under the surface
float3 bottom_at(float2 uv, float3 place, float away)
{
    float other = WaterDepth.y / (min(tex2D(Bottom, uv).r, 0.99999) - WaterDepth.x);
    return WaterCamera.xyz + (place - WaterCamera.xyz) * (other / away);
}

float4 WaterPS(WaterPoint at) : COLOR
{
    float away = at.on_screen.w, time = WaterDepth.z;
    float2 uv = at.on_screen.xy / away * float2(0.5, -0.5) + 0.5 + WaterScreen.xy * 0.5;
    float3 place = at.place;
    float scale = WaterScreen.z > 0 ? 0.6 : 1.0;                    // towns are seen from far, with small waves

    // three sizes of waves, each going its own way
    float2 p = place.xy / scale;
    float4 large = tex2D(Waves, p / 23.0 + time * float2(0.011, 0.007));
    float4 middle = tex2D(Waves, float2(p.x * 0.8 - p.y * 0.6, p.x * 0.6 + p.y * 0.8) / 11.0 + time * float2(-0.017, 0.013));
    float4 small = tex2D(Waves, float2(p.x * 0.3 + p.y * 0.95, p.y * 0.3 - p.x * 0.95) / 5.3 + time * float2(0.021, -0.031));
    float2 slope = ((large.xy - 0.5) * 0.9 + (middle.xy - 0.5) * 0.8 + (small.xy - 0.5) * 0.7) * WATER_WAVES;

    // what is under the surface, moved by the waves, more when deep. Not what stands in front of the water
    float3 bottom = bottom_at(uv, place, away);
    float depth = max(place.z - bottom.z, 0.0);
    float2 moved = uv + slope * float2(1.0, -1.0) * WATER_BEND * saturate(depth * 0.8) / away * float2(WaterScreen.x / WaterScreen.y, 1.0);
    float3 other = bottom_at(moved, place, away);
    if (other.z < place.z)
    {
        uv = moved;
        bottom = other;
    }
    float shallow = max(place.z - bottom.z, 0.0);
    float3 below = tex2D(Below, uv).rgb;

    float shadow = shadow_at(at.shadow);
    float3 light = lerp(at.sunlit.rgb, at.shaded.rgb, shadow) * 4.0;
    float explored = at.sunlit.w;

    // lines of light on the bottom, where two drawings meet
    float2 q = bottom.xy / scale;
    float first = tex2D(Waves, q / 9.0 + time * float2(0.017, 0.011) + slope * 0.09).a;
    float second = tex2D(Waves, float2(q.x * 0.6 + q.y * 0.8, q.y * 0.6 - q.x * 0.8) / 6.5 - time * float2(0.015, 0.019) - slope * 0.07).a;
    float lines = pow(saturate(1.0 - first * 1.3), 3.0) * pow(saturate(1.0 - second * 1.1), 2.0) * smoothstep(0.30, 0.75, middle.z);
    below *= 1.0 + (lines * 3.0 - 0.15) * WATER_LINES * saturate(shallow * 2.0) * (1.0 - 0.8 * shadow);

    // the deeper, the more of the color of the water
    float3 kept = exp(-shallow * 1.7 * WATER_CLEAR);
    float3 color = below * kept;
    float3 added = WATER_COLOR * light * (1.0 - kept.r) * (1.0 + (large.z + middle.z - 1.0) * 0.5);

    // reflections
    float3 to_eye = (WaterCamera.xyz - place) / length(WaterCamera.xyz - place);
    float3 normal = normalize(float3(-slope * 0.55, 1.0));
    float facing = saturate(dot(normal, to_eye));
    float mirror = 0.05 + 0.95 * pow(1.0 - facing, 3.0);
    float3 sky = lerp(float3(0.62, 0.78, 0.95), float3(1.0, 0.98, 0.95), smoothstep(0.35, 0.75, tex2D(Waves, p / 90.0 + slope * 0.05 + time * 0.0015).b)) * light * 0.7;
    float2 mirrored = float2(at.on_screen.x, at.on_screen.y) / away * 0.5 + 0.5 + slope * 0.03;
    sky = lerp(sky, tex2D(Mirrored, mirrored).rgb, WaterDepth.w);
    mirror = saturate(mirror * WATER_SKY);
    color *= 1.0 - mirror;
    added = added * (1.0 - mirror) + sky * mirror;

    // sparkles: the sun seldom stands in front of the camera, they are placed as if it did
    float3 sun = normalize(float3(WaterView.xy / max(length(WaterView.xy), 0.01) * 0.75 + WaterSun.xy * 0.25, 1.0));
    float2 fine = tex2D(Waves, p / 2.0 + time * float2(-0.05, 0.03)).xy - 0.5;
    float3 glint = normalize(float3(-(slope * 0.45 + fine * 0.75), 1.0));
    float sparkle = pow(saturate(dot(glint, normalize(sun + to_eye))), 300.0) * smoothstep(0.45, 0.70, large.z * 0.5 + middle.z * 0.5);
    added += sparkle * 0.55 * light * (1.0 - shadow) * WATER_SPARKLE;

    // foam: a line that comes and goes, broken by the waves
    float beat = smoothstep(0.0, 1.0, abs(frac(time * 0.11 + (large.z + middle.z) * 1.1) * 2.0 - 1.0));
    float shore = 1.0 - saturate(depth / (0.30 + 0.35 * beat));
    float foam = shore * smoothstep(0.75, 0.25, small.a * 0.6 + middle.a * 0.6 + (1.0 - shore) * 0.5);
    added = lerp(added, light * 0.75, saturate(foam * WATER_FOAM));
    color *= 1.0 - saturate(foam * WATER_FOAM);

    // what is under has the fog of the map already
    float fog = 1.0 - at.shaded.w;
    added = lerp(added, WaterFog.rgb * (1.0 - kept.g), fog);
    return float4(color + added * explored, saturate(depth * 7.0));
}

// Thick and still: nothing is seen through it. Green patches on dark mud, a dull reflection between them
float4 BogPS(WaterPoint at) : COLOR
{
    float away = at.on_screen.w, time = WaterDepth.z;
    float2 uv = at.on_screen.xy / away * float2(0.5, -0.5) + 0.5 + WaterScreen.xy * 0.5;
    float3 place = at.place;
    float depth = max(place.z - bottom_at(uv, place, away).z, 0.0);

    float2 p = place.xy;
    float4 large = tex2D(Waves, p / 29.0 + time * float2(0.0011, 0.0007));
    float4 middle = tex2D(Waves, float2(p.x * 0.8 - p.y * 0.6, p.x * 0.6 + p.y * 0.8) / 9.0 + time * float2(-0.0019, 0.0013));
    float4 small = tex2D(Waves, (p + (middle.xy - 0.5) * 0.8) / 2.6);
    float4 fine = tex2D(Waves, p.yx / 0.9 + (small.xy - 0.5) * 0.15);
    float3 picture = tex2D(Mirrored, p / 9.0 + (middle.xy - 0.5) * 0.12).rgb;          // the one of the game, for its colors

    float shadow = shadow_at(at.shadow);
    float3 light = lerp(at.sunlit.rgb, at.shaded.rgb, shadow) * 4.0;
    float scum = smoothstep(0.42, 0.60, large.z * 0.35 + middle.z * 0.32 + small.z * 0.23 + fine.z * 0.10);
    float3 color = lerp(BOG_COLOR, BOG_SCUM * (0.65 + 0.7 * fine.z), scum) * (0.7 + 1.6 * dot(picture, 0.333)) * light;

    // still water between the patches
    float2 slope = (middle.xy - 0.5) * 0.25 + (small.xy - 0.5) * 0.20;
    float3 normal = normalize(float3(-slope, 1.0)), to_eye = normalize(WaterCamera.xyz - place);
    float mirror = (0.04 + 0.60 * pow(1.0 - saturate(dot(normal, to_eye)), 3.0)) * (1.0 - scum * 0.85);
    color = lerp(color, float3(0.50, 0.56, 0.52) * light * 0.6, mirror);

    color = lerp(color, WaterFog.rgb, 1.0 - at.shaded.w);
    return float4(color * at.sunlit.w, saturate((depth - 0.02 + (fine.z - 0.5) * 0.10) * 6.0));
}

// Light of molten rock, from dark red to yellow. The game cuts at 1: more red than that turns to yellow, not to white
float3 molten(float heat)
{
    return float3(1.9 * heat * (0.35 + 0.65 * heat), 0.85 * pow(heat, 2.8), 0.12 * pow(heat, 6.0));
}

float4 LavaPS(WaterPoint at) : COLOR
{
    float away = at.on_screen.w, time = WaterDepth.z * LAVA_SPEED;
    float2 uv = at.on_screen.xy / away * float2(0.5, -0.5) + 0.5 + WaterScreen.xy * 0.5;
    float3 place = at.place;
    float depth = max(place.z - bottom_at(uv, place, away).z, 0.0);
    place.xy /= WaterScreen.z > 0 ? LAVA_TOWN : 1.0;

    // everything drifts, not at the same speed everywhere
    float2 p = place.xy - time * float2(0.16, 0.07);
    float4 large = tex2D(Waves, place.xy / 47.0 - time * float2(0.0016, -0.0011));
    float2 bent = p + (tex2D(Waves, p / 21.0 + time * 0.0021).xy - 0.5) * 0.9 + (large.xy - 0.5) * 1.2;
    float4 rough = tex2D(Waves, bent / 3.7);

    // plates of crust: distance to their sides, ragged. Some of the cracks have cooled down
    float4 grain = tex2D(Waves, bent / 1.35);
    float4 stone = tex2D(Waves, bent.yx / 0.9 + 0.21);
    float ragged = (rough.z - 0.5) * 0.14 + (grain.z - 0.5) * 0.10 + (stone.z - 0.5) * 0.06;
    float2 torn = bent + (rough.xy - 0.5) * 0.35 + (grain.xy - 0.5) * 0.10;
    float open = smoothstep(LAVA_CRUST - 0.05, LAVA_CRUST + 0.25, large.z + (rough.z - 0.5) * 0.15);     // where the crust is broken
    float alive = tex2D(Waves, place.xy / 13.0 + time * float2(0.009, 0.012)).z;                          // hotter and cooler, slowly
    float plate = tex2D(Waves, torn / 19.0).a + ragged;
    float piece = tex2D(Waves, torn.yx / 7.3 + 0.37).a + ragged;
    float heat = (1.0 - smoothstep(0.0, lerp(0.16, 0.60, open), plate)) * lerp(smoothstep(0.15, 0.60, alive), 1.0, open);
    heat = max(heat, (1.0 - smoothstep(0.0, lerp(0.12, 0.50, open), piece)) * lerp(smoothstep(0.45, 0.80, alive) * 0.6, 0.85, open));
    heat = saturate(heat * (0.70 + 0.35 * alive) + open * 0.25 * rough.z);
    heat = saturate(heat + (1.0 - saturate(depth / 0.35)) * 0.20);                                        // along the banks

    float shadow = WaterScreen.w > 0 ? 0.0 : shadow_at(at.shadow);
    float3 light = lerp(at.sunlit.rgb, at.shaded.rgb, shadow) * (WaterScreen.z > 0 ? 1.6 : 4.0);          // no sun in the pit of the town

    // rock: lumps, small cracks, and a dull red near the glowing ones
    float2 bumps = (rough.xy - 0.5) * 0.5 + (grain.xy - 0.5) * 0.6 + (stone.yx - 0.5) * 0.7;
    float side = dot(bumps, normalize(WaterSun.xy + 0.001));
    float3 crust = lerp(float3(0.085, 0.070, 0.066), float3(0.150, 0.115, 0.098), smoothstep(0.3, 0.7, stone.z * 0.5 + rough.z * 0.5));
    crust *= light * saturate(0.60 + side * 1.1) * smoothstep(-0.10, 0.14, grain.a);
    crust += float3(0.34, 0.040, 0.005) * pow(1.0 - saturate(min(plate * 1.7, piece * 2.6)), 3.0) * (0.3 + 0.9 * alive) * LAVA_GLOW;
    float3 color = lerp(crust, 0.0, smoothstep(0.15, 0.55, heat)) + molten(heat) * LAVA_GLOW;

    color = lerp(color, WaterFog.rgb, (1.0 - at.shaded.w) * (WaterScreen.z > 0 ? LAVA_TOWN_FOG : 1.0));
    return float4(color * at.sunlit.w, WaterScreen.w > 1.5 ? 0.0 : saturate((depth - 0.04 - ragged * 0.8) * 4.0));
}

#else

// ---------------------------------------------------------------- inputs

sampler2D Source : register(s0);
sampler2D NearBloom : register(s1);
sampler2D WideBloom : register(s2);
float4 Sizes : register(c0);        // source pixel size, target size
sampler2D DepthBuffer : register(s3);
sampler2D HalfSize : register(s4);      // red: light left by the occlusion, green: distance, blue: light shafts in the air
float4 Direction : register(c1);    // blur step
float4 Projection : register(c2);   // x scale, y scale, depth = z + w / distance
float4 View : register(c3);         // screen center, 1 when the depth can be used
float4 Fog : register(c4);          // visible part = x * distance + y
float4 FogColor : register(c5);
sampler2D Average : register(s5);       // one pixel: brightness of the scene
sampler2D ShaftCells : register(s6);    // place, 1 / width and strength of each light shaft
sampler2D Drawn : register(s7);         // the scene as drawn, before its tones: alpha above 1 on what makes its own light, below 0 on water, 1 without it
sampler2D CloudCells : register(s8);    // random values of the clouds
sampler2D Shining : register(s9);       // light added by the fire and the spells
float4 CameraPosition : register(c6);   // in the world, z up; w: distance of the ground at the screen center, 0 without
float4 CameraRight : register(c7);      // w: height of the ground
float4 CameraUp : register(c8);         // w: time, seconds
float4 CameraForward : register(c9);    // w: 1 in a town
float4 Sunlight : register(c10);        // direction of the light shafts; w: 1 when there are some
float4 SunColor : register(c11);        // brightest channel at 1; w: strength of the sun, 1 in daylight
float4 Clouds : register(c12);         // xy: where the sunlight goes sideways for each unit down; z: 1 where there is weather; w: 1 where clouds cast shadows
float4 PlaceParts[5] : register(c0);    // vertex shader: part of each line of LOOKS

// The look of the place shown, the same for all the pixels
struct Look
{
    float4 light : TEXCOORD1, dark : TEXCOORD2, haze : TEXCOORD3, tone : TEXCOORD4;
    float4 weather : TEXCOORD5;
};

static const float3 LUMA = float3(0.299, 0.587, 0.114);

void FullscreenVS(float4 position : POSITION, float2 uv : TEXCOORD0,
                  out float4 out_position : POSITION, out float2 out_uv : TEXCOORD0, out Look look)
{
    out_position = position;
    out_uv = uv;
    float4 sums[4] = { (float4)0, (float4)0, (float4)0, (float4)0 };
    look.weather = 0;
    for (int place = 0; place < 18; place++)
    {
        float part = PlaceParts[place / 4][place % 4];
        look.weather += WEATHERS[place] * part;
        for (int i = 0; i < 4; i++) sums[i] += lerp(LOOKS[0][i], LOOKS[place][i], PLACE_LOOKS) * part;
    }
    look.light = sums[0];
    look.dark = sums[1];
    look.haze = sums[2];
    look.tone = sums[3];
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

// Tones above LIGHT_FROM, drawn up to 4 by the game, brought back below white
float lowered(float tone)
{
    float room = 1.0 - LIGHT_FROM, over = max(tone - LIGHT_FROM, 0.0) / room, top = (4.0 - LIGHT_FROM) / room;
    return min(tone, LIGHT_FROM) + room * over * (1.0 + over / (top * top)) / (1.0 + over);
}

float strongest(float3 color) { return max(color.r, max(color.g, color.b)); }

// First pass. The light areas are lowered as a whole: each pixel follows the average of the similar ones around it, which
// keeps the drawing inside the area. Lowering each pixel by itself would flatten it
float4 TonePS(float2 uv : TEXCOORD0) : COLOR
{
    float4 drawn = tex2Dlod(Source, float4(uv, 0, 0));
    float3 color = drawn.rgb, effects = 0;
    float spell = 0;        // light of a spell received here, fire apart
    if (View.w > 0)
    {
        // what is around fire and spells receives their light
        effects = max(tex2Dlod(NearBloom, float4(uv, 0, 0)).rgb, 0.0);
        color = max(color - effects, 0.0);
        float3 around = 1.0 - exp(-tex2Dlod(WideBloom, float4(uv, 0, 0)).rgb * 2.0);
        color *= 1.0 + around * EFFECT_LIGHT;
        spell = strongest(around) * saturate(1.0 - (around.r - around.b) / max(strongest(around), 0.001) * 1.5);
    }
    float strength = strongest(effects);
    color = clamp(color, 0.0, 4.0);
    float tone = strongest(color);
    [branch] if (tone > LIGHT_FROM)
    {
        // fire, lava and spells are yellow because the game cuts their red: strong colors stay cut
        float3 as_drawn = saturate(color);
        float strong = smoothstep(0.35, 0.65, 1.0 - min(color.r, min(color.g, color.b)) / tone);
        float sum = tone, weights = 1.0;
        for (int i = 0; i < 24; i++)
        {
            float2 place = float2(cos(i * 2.39996), sin(i * 2.39996)) * sqrt((i + 0.5) / 24.0) * LIGHT_AREA;
            float other = min(strongest(tex2Dlod(Source, float4(uv + place * Sizes.xy, 0, 0)).rgb), 4.0);
            float weight = saturate(1.6 - 2.0 * abs(other - tone) / tone);
            sum += other * weight;
            weights += weight;
        }
        float area = sum / weights;
        color *= lowered(area) / area * pow(max(tone, 0.001) / area, LIGHT_CONTRAST * (1.0 - spell) * smoothstep(LIGHT_FROM, 1.0, tone));
        // the very light keeps less of the color of the sun: white feathers stay white
        color = lerp(color, strongest(color), LIGHT_WHITENESS * saturate((area - 0.8) * 2.0));
        // what still stands out above white
        tone = strongest(color);
        color *= lerp(1.0, (0.9 + 0.1 * (1.0 - exp((0.9 - tone) * 10.0))) / max(tone, 0.001), step(0.9, tone));
        // nor is what shines: the heart of an explosion or of a beam is white, not gray
        color = lerp(color, as_drawn, max(strong, saturate(strength * 3.0)));
    }
    // The effects drawn over each other add up far above white, where the game cuts them. Magic is lowered as a whole and
    // keeps its color, deep where it is weak. The flames keep the color the game gives them, up to white in their heart,
    // but reach it slowly: some drawing is left
    if (strength > 0.001)
    {
        float3 hue = max(effects / strength, 0.001);
        float heat = 1.0 - exp(-pow(strength * EFFECT_POWER, EFFECT_CONTRAST));
        float white = heat * heat * heat;
        float3 magic = pow(hue, lerp(EFFECT_COLOR, 0.9, white)) * heat * lerp(0.80, 0.96, white);
        magic = lerp(magic, 1.0, 0.65 * smoothstep(2.5, 8.0, strength));       // far above white, white again
        float3 flames = effects * EFFECT_FIRE;
        flames /= pow(1.0 + flames * flames * flames, 1.0 / 3.0);
        float fire = saturate((hue.r - hue.b) * 1.5);
        // the grain of what is behind does not show through an even light: a halo, a beam. Flames keep it, it is part of them
        [branch] if (heat > 0.05)
        {
            float3 behind = 0;
            float uneven = 0;
            for (int i = 0; i < 12; i++)
            {
                float2 place = uv + float2(cos(i * 2.39996), sin(i * 2.39996)) * sqrt((i + 0.5) / 12.0) * EFFECT_SMOOTH * Sizes.xy;
                float3 light = tex2Dlod(NearBloom, float4(place, 0, 0)).rgb;
                behind += min(max(tex2Dlod(Source, float4(place, 0, 0)).rgb - light, 0.0), 1.0);
                uneven += abs(strongest(light) - strength);
            }
            float smoother = (dot(behind, LUMA) / 12.0 + 0.02) / (dot(min(max(drawn.rgb - effects, 0.0), 1.0), LUMA) + 0.02);
            color *= pow(clamp(smoother, 0.4, 2.5), saturate(heat * 1.5) * (1.0 - fire * smoothstep(0.05, 0.20, uneven / 12.0 / strength)));
        }
        // strong magic hides the ground
        color = saturate(color) * (1.0 - heat * EFFECT_VEIL * (1.0 - fire));
        color = 1.0 - (1.0 - color) * (1.0 - lerp(magic, flames, fire));
        // what the game draws white in a warm light is white-hot: a beam, the heart of an explosion
        float hot = smoothstep(0.70, 1.20, min(drawn.r, min(drawn.g, drawn.b))) * saturate((hue.r - hue.b) * 5.0) * saturate(strength * 3.0);
        color = lerp(color, max(color, float3(1.0, 0.98, 0.93)), hot);
    }
    return float4(color, 1);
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
    float radius = min(AO_RADIUS * 2.0 / Projection.y * here.z, CameraForward.w > 0 ? AO_LARGEST_TOWN : AO_LARGEST);
    float on_screen = radius * Projection.y / (2.0 * here.z);
    float hidden = 0;
    for (int i = 0; i < AO_SAMPLES; i++)
    {
        float part = (i + 0.5) / AO_SAMPLES;
        float angle = turn + i * 2.3999632;
        float2 offset = float2(cos(angle) * Projection.x / Projection.y, sin(angle)) * sqrt(part) * on_screen;
        float3 other = position_at(uv + offset) - here;
        float size = length(other) + 0.0001;
        // how high the point is above the surface, less for the far ones: a model doesn't darken what is far behind it
        hidden += saturate(dot(other, normal) / size - 0.12) * saturate(1.0 - size / (radius * 1.6));
    }
    float light = 1.0 - saturate(hidden / AO_SAMPLES * 8.0);
    return float4(depth >= SKY ? 1.0 : light, here.z, 0, 1);
}

// Between the pixels at the same distance: the occlusion and the shafts together
float4 HalfSizeBlurPS(float2 uv : TEXCOORD0) : COLOR
{
    float3 here = tex2D(HalfSize, uv).rgb;
    float2 sum = here.rb;
    float weights = 1.0;
    for (int i = -4; i <= 4; i++)
    {
        float3 other = tex2D(HalfSize, uv + Direction.xy * i).rgb;
        float weight = i == 0 ? 0.0 : exp(-i * i * 0.1) * saturate(1.0 - abs(other.g - here.g) / (here.g * 0.02));
        sum += other.rb * weight;
        weights += weight;
    }
    sum /= weights;
    return float4(sum.x, here.g, sum.y, 1);
}

// ---------------------------------------------------------------- light shafts

float3 ray_at(float2 uv)
{
    float2 on_screen = (float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0) - View.xy) / Projection.xy;
    return CameraForward.xyz + CameraRight.xyz * on_screen.x + CameraUp.xyz * on_screen.y;
}

// Two grids on the ground, seen along the direction of the shafts: xy and zw
float4 shaft_grids_at(float3 place)
{
    float2 p = (place.xy - Sunlight.xy / Sunlight.z * (place.z - CameraRight.w)) / SHAFT_SPACING;
    return float4(p, float2(p.x * 0.8 - p.y * 0.6, p.x * 0.6 + p.y * 0.8) * 1.7 + 0.37);
}

#define SHAFT_CELLS 64.0    // squares of each grid kept in ShaftCells, side by side, around what the camera looks at

// One shaft in some of the squares, each with its place, width and slow rhythm. Drawn once per frame, read many times
float4 ShaftCellsPS(float2 uv : TEXCOORD0) : COLOR
{
    float2 at = floor(uv * float2(2.0, 1.0) * SHAFT_CELLS);
    float second = step(SHAFT_CELLS, at.x);
    at.x -= second * SHAFT_CELLS;
    float4 middle = shaft_grids_at(CameraPosition.xyz + CameraForward.xyz * CameraPosition.w);
    float2 first = floor(lerp(middle.xy, middle.zw, second)) - SHAFT_CELLS / 2.0;
    float2 square = at + SHAFT_CELLS * ceil((first - at) / SHAFT_CELLS);
    float4 random = frac(sin(dot(square, float2(12.9898, 78.233)) + (second > 0.5 ? 5.0 : 1.0)) * float4(43758.5453, 22578.1459, 19642.349, 31415.927));
    float width = lerp(0.10, 0.24, random.z);
    return float4(0.25 + random.xy * 0.5, 1.0 / width, smoothstep(0.35, 0.85, 0.5 + 0.5 * sin(CameraUp.w * 0.12 + random.w * 6.2831853)));
}

float shaft_grid(float2 p, float2 table)
{
    float2 square = floor(p);
    float4 shaft = tex2Dlod(ShaftCells, float4(frac((square + 0.5) / SHAFT_CELLS) * float2(0.5, 1.0) + table, 0, 0));
    float edge = saturate(1.0 - length(p - square - shaft.xy) * shaft.z);
    return edge * edge * (3.0 - 2.0 * edge) * shaft.w;
}

// How much sunlight passes at a point: the same all along the direction of the shafts
float sunlight_at(float3 place)
{
    float4 p = shaft_grids_at(place);
    return saturate(shaft_grid(p.xy, 0.0) + shaft_grid(p.zw, float2(0.5, 0.0)) * 0.7);
}

#define SHAFT_STEPS 20

// Sunlight crossed between the eye and the ground, added to the image of the occlusion
float4 ShaftsPS(float2 uv : TEXCOORD0) : COLOR
{
    float2 occlusion = tex2Dlod(HalfSize, float4(uv, 0, 0)).rg;
    float away = occlusion.g;
    float3 ray = ray_at(uv);
    float top = CameraRight.w + SHAFT_HEIGHT;
    // from where the ray enters the lit layer of air to what it reaches
    float from = ray.z < -0.001 ? max((top - CameraPosition.z) / ray.z, 0.0) : 0.0;
    float to = min(away, CameraPosition.w * 2.5);
    float sum = 0;
    float turn = frac(52.9829189 * frac(dot(floor(uv * Sizes.zw), float2(0.06711056, 0.00583715))));
    if (Sunlight.w > 0 && to > from)
    {
        for (int i = 0; i < SHAFT_STEPS; i++)
        {
            float3 place = CameraPosition.xyz + ray * lerp(from, to, (i + turn) / SHAFT_STEPS);
            float height = (place.z - CameraRight.w) / SHAFT_HEIGHT;
            sum += sunlight_at(place) * saturate(1.0 - height) * saturate(height * 4.0 + 0.5);
        }
        sum *= (to - from) / SHAFT_STEPS / SHAFT_SPACING * 3.0;
    }
    return float4(occlusion, sum, 1);
}

// Light left and shafts, half size to full size: the ones of the four nearest pixels at the same distance, without crossing the
// edges of the models
float2 half_size_at(float2 uv, float away)
{
    float2 sum = 0;
    float weights = 0;
    for (int i = 0; i < 4; i++)
    {
        float3 other = tex2Dlod(HalfSize, float4(uv + Sizes.xy * (float2(i % 2, i / 2) * 2.0 - 1.0), 0, 0)).rgb;
        float weight = 1.0 / (0.002 + abs(other.g - away) / away);
        sum += other.rb * weight;
        weights += weight;
    }
    return sum / weights;
}

// ---------------------------------------------------------------- clouds

// The time starts again each hour: the pattern repeats every 64 squares, and moves by a multiple of that in an hour
#define CLOUD_PERIOD 64.0

// A random value for each corner of the squares, drawn once per frame and read by the four squares around it: when each
// one computes it, the roundings make them disagree and the edges of the squares show
float4 CloudCellsPS(float2 uv : TEXCOORD0) : COLOR
{
    return frac(sin(dot(floor(uv * CLOUD_PERIOD), float2(12.9898, 78.233))) * 43758.5453);
}

float cloud_corner(float2 square)
{
    return tex2Dlod(CloudCells, float4(frac((square + 0.5) / CLOUD_PERIOD), 0, 0)).r;
}

float cloud_layer(float2 p)
{
    float2 square = floor(p), part = p - square;
    part = part * part * part * (part * (part * 6.0 - 15.0) + 10.0);
    return lerp(lerp(cloud_corner(square), cloud_corner(square + float2(1, 0)), part.x),
                lerp(cloud_corner(square + float2(0, 1)), cloud_corner(square + 1.0), part.x), part.y);
}

// 1 in the middle of the shadow of a cloud. The wind blows along x of the pattern, turned from the axes of the map
float cloud_at(float3 place)
{
    float2 p = place.xy + Clouds.xy * (place.z - CameraRight.w);        // where this sunlight would reach the ground
    p = float2(p.x * 0.87 + p.y * 0.49, p.y * 0.87 - p.x * 0.49) / CLOUD_SIZE;
    float moved = CameraUp.w * max(round(CLOUD_SPEED * 3600.0 / (CLOUD_SIZE * CLOUD_PERIOD)), 1.0) * CLOUD_PERIOD / 3600.0;
    // the small shapes go a little faster than the large ones: the clouds change slowly
    float shape = cloud_layer(p - float2(moved, 0)) * 0.70 + cloud_layer(p * 2.0 + 17.0 - float2(moved * 3.0, 0)) * 0.30;
    return smoothstep(-0.15, 0.15, shape - 0.80 + 0.60 * CLOUD_COVER);
}

// Mist lying on the ground, in slow banks: 1 where it is the thickest
float mist_at(float3 place)
{
    float2 p = place.xy / 9.0;
    float moved = CameraUp.w * CLOUD_PERIOD / 3600.0;
    float banks = cloud_layer(p + float2(moved, moved)) * 0.6 + cloud_layer(p.yx * 2.3 + float2(5.0 - moved * 2.0, 0)) * 0.4;
    return (0.45 + 0.55 * smoothstep(0.25, 0.75, banks)) * exp(-max(place.z - CameraRight.w, 0.0) / 6.0);
}

// ---------------------------------------------------------------- weather

float random_at(float2 cell) { return cloud_corner(cell); }

// What falls is drawn on sheets facing the camera, at several distances, fixed in the world: they slide over each other when
// the view moves. Position on one of them, x across the fall and y along it, moving with it
float2 falling_at(float2 on_screen, float sheet, float3 speed)
{
    float2 p = float2(dot(CameraPosition.xyz, CameraRight.xyz), dot(CameraPosition.xyz, CameraUp.xyz)) + on_screen * sheet;
    float2 fall = float2(dot(speed, CameraRight.xyz), dot(speed, CameraUp.xyz));
    float fast = max(length(fall), 0.01);
    fall /= fast;
    return float2(p.x * fall.y - p.y * fall.x, dot(p, fall) - fast * CameraUp.w);
}

float rain_at(float2 on_screen, float sheet, float pixel)
{
    const float2 size = float2(0.30, 1.5);
    float2 p = falling_at(on_screen, sheet, float3(2.2, 0.9, -17.0)) / size;
    float column = floor(p.x);
    p.y += random_at(float2(column, 3.0)) * 37.0;
    float2 cell = float2(column, floor(p.y)), part = p - cell;
    float across = abs(part.x - 0.2 - 0.6 * random_at(cell + 11.0)) * size.x;
    float width = 0.010, seen = max(width, pixel);          // thinner than a pixel: fainter instead
    float along = saturate(part.y * 2.2) * saturate((1.0 - part.y) * 6.0) * step(0.35, part.y + 0.35);
    return saturate(1.0 - across / seen) * along * (width / seen) * step(random_at(cell), 0.45);
}

// x: how much of it covers the pixel, y: a random value of the flake
float2 flake_at(float2 on_screen, float sheet, float pixel, float3 speed, float cell_size, float radius, float part_filled)
{
    float2 p = falling_at(on_screen, sheet, speed) / cell_size;
    float2 cell = floor(p);
    float value = random_at(cell), other = random_at(cell + float2(23.0, 7.0));
    float2 middle = 0.5 + float2(sin(CameraUp.w * (0.7 + value) + other * 40.0), cos(CameraUp.w * 0.6 + value * 40.0)) * 0.22;
    float away = length(p - cell - middle) * cell_size, size = radius * (0.6 + 0.8 * other);
    float seen = max(size, pixel);
    return float2(saturate((1.0 - away / seen) * 1.8) * (size * size) / (seen * seen) * step(value, part_filled), other);
}

// Rings where the drops hit the ground
float splashes_at(float3 place)
{
    float2 p = place.xy / 0.75, cell = floor(p);
    float time = CameraUp.w * 1.9 + random_at(cell) * 9.0, turn = floor(time), age = time - turn;
    float2 middle = 0.3 + 0.4 * float2(random_at(cell + turn * 3.0), random_at(cell - turn * 5.0 + 9.0));
    float ring = abs(length(p - cell - middle) - age * 0.24);
    return saturate(1.0 - ring / 0.055) * (1.0 - age) * (1.0 - age) * saturate(1.0 - abs(place.z - CameraRight.w) * 1.5);
}

// Long veils of sand running over the ground
float blown_at(float3 place)
{
    float2 p = float2(place.x * 0.87 + place.y * 0.49, place.y * 0.87 - place.x * 0.49);
    float time = CameraUp.w;
    p.y += sin(p.x * 0.23 + time * 0.4) * 0.5;
    float veil = cloud_layer(float2((p.x - time * 5.4) / 8.0, p.y / 1.5)) * 0.6 + cloud_layer(float2((p.x - time * 7.2) / 4.0, p.y / 0.6 + 9.0)) * 0.4;
    float gust = cloud_layer(float2((p.x - time * 3.6) / 27.0, p.y / 19.0 + 31.0));
    return (0.15 + 0.85 * smoothstep(0.45, 0.80, veil)) * smoothstep(0.15, 0.75, gust) * exp(-max(place.z - CameraRight.w, 0.0) / 3.0);
}

// Over the finished image, in front of what is further
float3 with_weather(float3 color, float2 uv, float away, float4 weather, float3 dust, float explored)
{
    // both waves start again with the time, each hour
    float turn = CameraUp.w / 3600.0 * 6.2831853, wave = (sin(turn * 13.0) + 0.6 * sin(turn * 21.0 + 1.0)) / 1.6;
    float rain = weather.x * smoothstep(-0.2, 0.2, wave + (WEATHER_SHOWERS * 2.0 - 1.0) * 1.2) * WEATHER;
    float others = (0.70 + 0.30 * wave) * WEATHER;
    float2 on_screen = (float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0) - View.xy) / Projection.xy;
    float3 place = CameraPosition.xyz + ray_at(uv) * away;
    float pixel = 2.0 * Sizes.x / Projection.x;             // its width, at a distance of 1

    if (rain > 0.01)
    {
        color = lerp(color, dot(color, LUMA) * float3(0.92, 0.99, 1.08), 0.16 * rain) * (1.0 - 0.04 * rain);     // the sun is hidden
        float drops = splashes_at(place) * 0.9;
        for (int i = 0; i < 4; i++)
        {
            float sheet = CameraPosition.w * (0.34 + 0.17 * i);
            if (sheet < away) drops += rain_at(on_screen + i * 0.37, sheet, pixel * sheet);
        }
        color = lerp(color, float3(0.72, 0.78, 0.84), saturate(drops * 0.24 * rain) * explored);
    }
    if (weather.y > 0.01)
    {
        // small and sparse: big slow flakes look like a fairy tale, streaks like a blizzard
        float flakes = 0;
        for (int i = 0; i < 6; i++)
        {
            float sheet = CameraPosition.w * (0.32 + 0.125 * i);
            if (sheet < away) flakes += flake_at(on_screen + i * 0.41, sheet, pixel * sheet, float3(1.3, 0.7, -3.2), 1.05, 0.027, 0.50 * others).x;
        }
        color = lerp(color, float3(0.86, 0.89, 0.92), saturate(flakes * 0.60) * saturate(weather.y) * explored);
    }
    if (weather.z > 0.01) color = lerp(color, dust, blown_at(place) * weather.z * others * 0.38 * explored);
    if (weather.w > 0.01)
        for (int i = 0; i < 4; i++)
        {
            float sheet = CameraPosition.w * (0.34 + 0.17 * i);
            float2 flake = sheet < away ? flake_at(on_screen + i * 0.43, sheet, pixel * sheet, float3(0.7, 0.5, -0.9), 1.15, 0.045, 0.45 * others) : 0.0;
            // a few still burn
            color = lerp(color, flake.y > 0.65 ? float3(1.0, 0.55, 0.16) : float3(0.50, 0.46, 0.44), flake.x * 0.75 * weather.w * explored);
        }
    return color;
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

// 0 in a normal scene, 1 in a bright one: average of 16 points of the wide glow. Drawn in one pixel, the same for the whole screen
float4 AveragePS() : COLOR
{
    float sum = 0;
    for (int y = 0; y < 4; y++)
        for (int x = 0; x < 4; x++)
            sum += dot(tex2Dlod(WideBloom, float4((float2(x, y) + 0.5) * 0.25, 0, 0)).rgb, LUMA);
    return smoothstep(BRIGHT_FROM, BRIGHT_TO, sum / 16.0);
}

float3 graded(float3 color, float bright, Look look)
{
    // the exposure and the contrast would both flatten the lightest tones, which the game already draws very bright: they
    // leave them alone, and what is just below white gets darker
    float light = smoothstep(0.45, 0.95, dot(saturate(color), LUMA));
    color = saturate(color * lerp(lerp(EXPOSURE, 1.0, bright) * look.tone.x, 1.0, light));
    color = lerp(color, color * color * (3.0 - 2.0 * color), (CONTRAST + look.tone.y) * (1.0 - light));
    color *= pow(max(dot(color, LUMA), 0.001), LIGHT_DETAIL * light * (1.0 - 0.7 * bright));

    float level = dot(color, LUMA);
    float shadows = 1.0 - smoothstep(0.0, 0.45, level);
    float highlights = smoothstep(0.50, 1.0, level);
    float3 tint = lerp(lerp(MIDTONE_TINT, SHADOW_TINT, shadows), HIGHLIGHT_TINT, highlights);
    color *= lerp(1.0, tint, (1.0 - bright * BRIGHT_LESS_GOLD) * lerp(look.light.w, 1.0, shadows) * (1.0 - 0.5 * light));
    color *= lerp(look.light.rgb, look.dark.rgb, shadows);

    // what the green has over both other channels goes partly to the red
    float green = max(color.g - max(color.r, color.b), 0.0);
    color += float3(0.95, -0.25, 0.0) * green * GREEN_WARMTH * look.light.w * 2.0;

    level = dot(color, LUMA);
    float saturation = max(color.r, max(color.g, color.b)) - min(color.r, min(color.g, color.b));
    color = max(lerp(level.xxx, color, look.dark.w + VIBRANCE * (1.0 - saturate(saturation * 1.4))), 0.0);

    // the tints go over 1: the top of the range is compressed, not cut
    float3 over = max(color - 0.85, 0.0);
    return min(color, 0.85) + 0.15 * (1.0 - exp(-over / 0.15));
}

float4 CompositePS(float2 uv : TEXCOORD0, Look look) : COLOR
{
    float3 color = sharpened(uv);
    float haze = 0, shafts = 0, distant = 0, mist = 0, away = 0;
    // the unexplored parts of the map are drawn in black: no light nor haze there, it would show what they hide
    float explored = saturate(max(color.r, max(color.g, color.b)) * 8.0 - 0.1);
    // fire and spells keep their colors: the look of the place is for what it lights
    float burning = 0;
    if (View.w > 0)
    {
        float3 shining = max(tex2Dlod(Shining, float4(uv, 0, 0)).rgb, 0.0);
        burning = saturate(max(shining.r, max(shining.g, shining.b)) * 1.5);
        look.light = lerp(look.light, 1.0, burning);
        look.dark = lerp(look.dark, 1.0, burning);
        look.tone.xy = lerp(look.tone.xy, float2(1.0, 0.0), burning);
    }
    if (View.z > 0)
    {
        away = distance_at(uv);
        haze = fog_at(away);
        float2 half_size = half_size_at(uv, away);
        float light = lerp(1.0, half_size.x, AO_STRENGTH * (1.0 - haze));       // no shadow in the fog
        // lava and fire make their own light: known when drawn, or bright and nearly without blue, which no lit ground is
        float mark = tex2Dlod(Drawn, float4(uv, 0, 0)).a;
        float glowing = saturate(mark - 1.0);
        light = lerp(light, 1.0, saturate(-mark));          // on water it would be the shadows of the bottom
        // white surfaces send the light back into their own hollows: snow has no dark ones
        light = lerp(light, 1.0, AO_BRIGHT * smoothstep(0.25, 0.75, dot(color, LUMA)));
        glowing = max(glowing, smoothstep(0.35, 0.65, color.r) * smoothstep(0.62, 0.80, 1.0 - color.b / max(color.r, 0.001)));
        glowing = max(glowing, burning);
        color *= lerp(AO_COLOR, 1.0, lerp(light, 1.0, glowing));
        if (Clouds.w > 0 && CLOUDS > 0)
        {
            float cloud = cloud_at(CameraPosition.xyz + ray_at(uv) * away);
            color *= lerp(1.0, 1.0 + CLOUD_GAPS - cloud * (CLOUDS + CLOUD_GAPS) * CLOUD_TINT, Clouds.w * (1.0 - glowing) * (1.0 - saturate(look.tone.w * 1.8)));      // the sun is weak in the mist
        }
        if (look.tone.w > 0.01 && CameraPosition.w > 0) mist = mist_at(CameraPosition.xyz + ray_at(uv) * away) * look.tone.w * explored * (1.0 - 0.85 * glowing);
        haze = tex2Dlod(DepthBuffer, float4(uv, 0, 0)).r >= SKY ? 0.0 : sqrt(haze) * HAZE;
        color = lerp(color, FogColor.rgb * HAZE_TINT, haze);

        if (Sunlight.w > 0)
        {
            float amount = SHAFTS * SunColor.w * light;
            shafts = half_size.y * amount * explored;
            color *= 1.0 + sunlight_at(CameraPosition.xyz + ray_at(uv) * away) * amount * SHAFT_SPOTS * (1.0 - 0.8 * saturate(dot(color, LUMA)));
        }
        if (CameraPosition.w > 0) distant = saturate((away / CameraPosition.w - 0.85) * 0.8) * explored;
    }
    float bright = tex2Dlod(Average, float4(0.5, 0.5, 0, 0)).r;
    color = lerp(color, graded(color, bright, look), STRENGTH);
    color = lerp(color, look.haze.rgb, 1.0 - (1.0 - distant * look.haze.w) * (1.0 - mist));
    color = 1.0 - (1.0 - saturate(color)) * (1.0 - saturate(shafts * SunColor.rgb * SHAFT_TINT));

    float3 glow = tex2D(NearBloom, uv).rgb * 0.55 + tex2D(WideBloom, uv).rgb * 0.75;
    glow = saturate(glow * lerp(BLOOM_TINT, 1.0, bright * BRIGHT_LESS_GOLD) * BLOOM_STRENGTH * look.tone.z * (1.0 - bright * BRIGHT_LESS_GLOW));
    // the glow of a place depends on its surroundings only, so that limiting it keeps the lines drawn there
    float most = max(glow.r, max(glow.g, glow.b));
    glow /= sqrt(1.0 + most * most / (BLOOM_LARGEST * BLOOM_LARGEST));
    color = 1.0 - (1.0 - saturate(color)) * (1.0 - glow);       // never burns out

    if (Clouds.z > 0 && WEATHER > 0) color = with_weather(color, uv, away, look.weather, lerp(look.haze.rgb, float3(0.95, 0.86, 0.74), 0.55), explored);

    float2 from_center = (uv - 0.5) * float2(1.0, 0.85);
    color *= 1.0 - VIGNETTE * smoothstep(0.18, 0.62, dot(from_center, from_center) * 1.6);

    // a little noise below one color step hides banding in the sky
    float noise = frac(52.9829189 * frac(dot(uv * Sizes.zw, float2(0.06711056, 0.00583715))));
    return float4(color + (noise - 0.5) / 255.0, 1);
}

// ---------------------------------------------------------------- edge smoothing

float level_at(float2 uv)
{
    return dot(tex2Dlod(Source, float4(uv, 0, 0)).rgb, LUMA);
}

// Finds the edge a pixel is on, follows it to both ends, and moves the pixel towards the other side of the edge as much
// as a slanted line would cover it (the FXAA method)
float4 SmoothPS(float2 uv : TEXCOORD0) : COLOR
{
    float3 color = tex2Dlod(Source, float4(uv, 0, 0)).rgb;
    float2 pixel = Sizes.xy;
    float here = dot(color, LUMA);
    float up = level_at(uv - float2(0, pixel.y)), down = level_at(uv + float2(0, pixel.y));
    float left = level_at(uv - float2(pixel.x, 0)), right = level_at(uv + float2(pixel.x, 0));
    float highest = max(here, max(max(up, down), max(left, right)));
    float lowest = min(here, min(min(up, down), min(left, right)));
    float range = highest - lowest;
    if (EDGE_SMOOTHING > 0 && range > max(0.045, highest * 0.14))
    {
        float up_left = level_at(uv - pixel), down_right = level_at(uv + pixel);
        float up_right = level_at(uv + float2(pixel.x, -pixel.y)), down_left = level_at(uv + float2(-pixel.x, pixel.y));
        float across_rows = abs(up_left + down_left - 2 * left) + 2 * abs(up + down - 2 * here) + abs(up_right + down_right - 2 * right);
        float across_columns = abs(up_left + up_right - 2 * up) + 2 * abs(left + right - 2 * here) + abs(down_left + down_right - 2 * down);
        bool horizontal = across_rows >= across_columns;

        // the side of the pixel the edge is on
        float before = horizontal ? up : left, after = horizontal ? down : right;
        bool is_before = abs(before - here) >= abs(after - here);
        float2 to_edge = horizontal ? float2(0, pixel.y) : float2(pixel.x, 0);
        if (is_before) to_edge = -to_edge;
        float other = is_before ? before : after;
        float middle = (here + other) * 0.5, slope = abs(other - here) * 0.25;

        // both ends of the edge, sampled between the two sides
        float2 along = horizontal ? float2(pixel.x, 0) : float2(0, pixel.y);
        float2 start = uv + to_edge * 0.5;
        float length_back = 0, length_ahead = 0, back = 0, ahead = 0;
        bool found_back = false, found_ahead = false;
        for (int i = 0; i < 9; i++)
        {
            float step_size = i < 3 ? 1.0 : i < 6 ? 2.0 : 4.0;
            if (!found_back)
            {
                length_back += step_size;
                back = level_at(start - along * length_back) - middle;
                found_back = abs(back) >= slope;
            }
            if (!found_ahead)
            {
                length_ahead += step_size;
                ahead = level_at(start + along * length_ahead) - middle;
                found_ahead = abs(ahead) >= slope;
            }
        }
        float nearest = min(length_back, length_ahead);
        float end = length_back < length_ahead ? back : ahead;
        float move = (end < 0) != (here - middle < 0) ? 0.5 - nearest / (length_back + length_ahead) : 0;

        // lone pixels and thin lines, which have no edge to follow
        float around = ((up + down + left + right) * 2 + up_left + up_right + down_left + down_right) / 12.0;
        float lone = smoothstep(0, 1, saturate(abs(around - here) / range));
        move = max(move, lone * lone * EDGE_SMOOTHING);
        color = tex2Dlod(Source, float4(uv + to_edge * move, 0, 0)).rgb;
    }
    return float4(color, 1);
}

#endif
