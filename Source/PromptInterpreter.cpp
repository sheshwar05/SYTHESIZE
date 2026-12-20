#include "PromptInterpreter.h"

#include "Parameters.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace sythesize
{

namespace
{
enum Axis : std::size_t
{
    HarmonicRichness = 0,
    TonalDensity,
    StereoWidth,
    TransientSharpness,
    ModulationMovement,
    Saturation,
    SpatialDepth,
    Brightness,
    Warmth,
    VintageDrift,
    AirTexture,
    WeightSub,
    SustainLength,
    ResonanceChar,
    kNumAxes
};

struct LexiconEntry
{
    const char* token;
    Axis        axis;
    float       delta;
};

// Purely acoustic / timbral / structural vocabulary (no artist names or presets).
constexpr LexiconEntry kLexicon[] = {
    // Harmonic richness
    { "harmonic",   HarmonicRichness,  0.34f },
    { "rich",       HarmonicRichness,  0.28f },
    { "complex",    HarmonicRichness,  0.30f },
    { "brassy",     HarmonicRichness,  0.38f },
    { "brass",      HarmonicRichness,  0.34f },
    { "saw",        HarmonicRichness,  0.36f },
    { "sawtooth",   HarmonicRichness,  0.38f },
    { "buzzy",      HarmonicRichness,  0.35f },
    { "metallic",   HarmonicRichness,  0.36f },
    { "reed",       HarmonicRichness,  0.24f },
    { "square",     HarmonicRichness,  0.28f },
    { "hollow",     HarmonicRichness, -0.18f },
    { "pure",       HarmonicRichness, -0.38f },
    { "sine",       HarmonicRichness, -0.42f },
    { "simple",     HarmonicRichness, -0.28f },
    { "mellow",     HarmonicRichness, -0.22f },
    { "flute",      HarmonicRichness, -0.28f },

    // Tonal density
    { "thick",      TonalDensity,  0.36f },
    { "fat",        TonalDensity,  0.38f },
    { "huge",       TonalDensity,  0.36f },
    { "massive",    TonalDensity,  0.40f },
    { "lush",       TonalDensity,  0.34f },
    { "dense",      TonalDensity,  0.36f },
    { "stacked",    TonalDensity,  0.38f },
    { "layered",    TonalDensity,  0.32f },
    { "wall",       TonalDensity,  0.38f },
    { "swarm",      TonalDensity,  0.34f },
    { "choir",      TonalDensity,  0.30f },
    { "full",       TonalDensity,  0.24f },
    { "thin",       TonalDensity, -0.34f },
    { "sparse",     TonalDensity, -0.30f },
    { "minimal",    TonalDensity, -0.32f },
    { "delicate",   TonalDensity, -0.26f },
    { "solo",       TonalDensity, -0.28f },
    { "fragile",    TonalDensity, -0.26f },
    { "intimate",   TonalDensity, -0.22f },

    // Stereo width
    { "wide",       StereoWidth,  0.38f },
    { "widescreen", StereoWidth,  0.42f },
    { "panoramic",  StereoWidth,  0.42f },
    { "stereo",     StereoWidth,  0.32f },
    { "spread",     StereoWidth,  0.34f },
    { "expansive",  StereoWidth,  0.36f },
    { "vast",       StereoWidth,  0.34f },
    { "spacious",   StereoWidth,  0.30f },
    { "soaring",    StereoWidth,  0.28f },
    { "cinematic",  StereoWidth,  0.32f },
    { "mono",       StereoWidth, -0.48f },
    { "centered",   StereoWidth, -0.36f },
    { "narrow",     StereoWidth, -0.36f },
    { "focused",    StereoWidth, -0.24f },

    // Transient sharpness
    { "plucky",     TransientSharpness,  0.40f },
    { "pluck",      TransientSharpness,  0.40f },
    { "snappy",     TransientSharpness,  0.38f },
    { "punchy",     TransientSharpness,  0.36f },
    { "punch",      TransientSharpness,  0.34f },
    { "percussive", TransientSharpness,  0.42f },
    { "staccato",   TransientSharpness,  0.42f },
    { "sharp",      TransientSharpness,  0.32f },
    { "tight",      TransientSharpness,  0.30f },
    { "stab",       TransientSharpness,  0.38f },
    { "hit",        TransientSharpness,  0.36f },
    { "mallet",     TransientSharpness,  0.36f },
    { "bell",       TransientSharpness,  0.32f },
    { "key",        TransientSharpness,  0.28f },
    { "keys",       TransientSharpness,  0.28f },
    { "slow",       TransientSharpness, -0.38f },
    { "swell",      TransientSharpness, -0.40f },
    { "swelling",   TransientSharpness, -0.40f },
    { "pad",        TransientSharpness, -0.34f },
    { "soft",       TransientSharpness, -0.28f },
    { "gentle",     TransientSharpness, -0.24f },
    { "legato",     TransientSharpness, -0.28f },
    { "blooming",   TransientSharpness, -0.32f },

    // Modulation movement
    { "moving",     ModulationMovement,  0.34f },
    { "evolving",   ModulationMovement,  0.38f },
    { "wobbly",     ModulationMovement,  0.42f },
    { "wobble",     ModulationMovement,  0.42f },
    { "swirling",   ModulationMovement,  0.36f },
    { "pulsing",    ModulationMovement,  0.38f },
    { "pulse",      ModulationMovement,  0.34f },
    { "breathing",  ModulationMovement,  0.32f },
    { "animated",   ModulationMovement,  0.34f },
    { "undulating", ModulationMovement,  0.36f },
    { "liquid",     ModulationMovement,  0.30f },
    { "hypnotic",   ModulationMovement,  0.30f },
    { "vibrato",    ModulationMovement,  0.34f },
    { "tremolo",    ModulationMovement,  0.34f },
    { "chorus",     ModulationMovement,  0.26f },
    { "shimmering", ModulationMovement,  0.26f },
    { "static",     ModulationMovement, -0.42f },
    { "steady",     ModulationMovement, -0.34f },
    { "still",      ModulationMovement, -0.38f },
    { "frozen",     ModulationMovement, -0.34f },
    { "locked",     ModulationMovement, -0.32f },

    // Saturation
    { "gritty",     Saturation,  0.38f },
    { "grit",       Saturation,  0.36f },
    { "distorted",  Saturation,  0.45f },
    { "distortion", Saturation,  0.45f },
    { "crunchy",    Saturation,  0.36f },
    { "fuzzy",      Saturation,  0.40f },
    { "fuzz",       Saturation,  0.40f },
    { "dirty",      Saturation,  0.36f },
    { "raw",        Saturation,  0.30f },
    { "aggressive", Saturation,  0.40f },
    { "saturated",  Saturation,  0.36f },
    { "overdriven", Saturation,  0.40f },
    { "drive",      Saturation,  0.30f },
    { "driven",     Saturation,  0.34f },
    { "abrasive",   Saturation,  0.42f },
    { "industrial", Saturation,  0.42f },
    { "harsh",      Saturation,  0.34f },
    { "heavy",      Saturation,  0.24f },
    { "clean",      Saturation, -0.38f },
    { "pristine",   Saturation, -0.42f },
    { "transparent",Saturation, -0.36f },
    { "pure",       Saturation, -0.30f },
    { "silk",       Saturation, -0.24f },
    { "silky",      Saturation, -0.24f },

    // Spatial depth
    { "cavernous",   SpatialDepth,  0.42f },
    { "ethereal",    SpatialDepth,  0.40f },
    { "ambient",     SpatialDepth,  0.38f },
    { "atmospheric", SpatialDepth,  0.36f },
    { "distant",     SpatialDepth,  0.34f },
    { "echo",        SpatialDepth,  0.34f },
    { "echoing",     SpatialDepth,  0.34f },
    { "delay",       SpatialDepth,  0.30f },
    { "reverb",      SpatialDepth,  0.32f },
    { "hall",        SpatialDepth,  0.32f },
    { "cathedral",   SpatialDepth,  0.44f },
    { "dreamy",      SpatialDepth,  0.34f },
    { "floating",    SpatialDepth,  0.34f },
    { "foggy",       SpatialDepth,  0.30f },
    { "space",       SpatialDepth,  0.34f },
    { "spatial",     SpatialDepth,  0.34f },
    { "cosmic",      SpatialDepth,  0.36f },
    { "dry",         SpatialDepth, -0.45f },
    { "close",       SpatialDepth, -0.32f },
    { "dead",        SpatialDepth, -0.44f },
    { "upfront",     SpatialDepth, -0.30f },
    { "intimate",    SpatialDepth, -0.26f },

    // Brightness
    { "bright",      Brightness,  0.38f },
    { "sparkling",   Brightness,  0.36f },
    { "sparkle",     Brightness,  0.34f },
    { "glossy",      Brightness,  0.32f },
    { "glassy",      Brightness,  0.34f },
    { "glass",       Brightness,  0.30f },
    { "crystalline", Brightness,  0.40f },
    { "crystal",     Brightness,  0.38f },
    { "icy",         Brightness,  0.32f },
    { "ice",         Brightness,  0.30f },
    { "crisp",       Brightness,  0.28f },
    { "open",        Brightness,  0.28f },
    { "edgy",        Brightness,  0.26f },
    { "cutting",     Brightness,  0.32f },
    { "sizzling",    Brightness,  0.36f },
    { "dark",        Brightness, -0.38f },
    { "murky",       Brightness, -0.36f },
    { "muffled",     Brightness, -0.42f },
    { "muted",       Brightness, -0.34f },
    { "somber",      Brightness, -0.28f },
    { "nocturnal",   Brightness, -0.30f },
    { "brooding",    Brightness, -0.32f },
    { "smoky",       Brightness, -0.28f },
    { "veiled",      Brightness, -0.30f },
    { "shadowy",     Brightness, -0.32f },

    // Warmth
    { "warm",       Warmth,  0.40f },
    { "cozy",       Warmth,  0.34f },
    { "creamy",     Warmth,  0.36f },
    { "silky",      Warmth,  0.30f },
    { "round",      Warmth,  0.30f },
    { "velvety",    Warmth,  0.36f },
    { "golden",     Warmth,  0.30f },
    { "smooth",     Warmth,  0.26f },
    { "organic",    Warmth,  0.28f },
    { "soulful",    Warmth,  0.26f },
    { "analog",     Warmth,  0.30f },
    { "analogue",   Warmth,  0.30f },
    { "cold",       Warmth, -0.38f },
    { "clinical",   Warmth, -0.38f },
    { "sterile",    Warmth, -0.38f },
    { "digital",    Warmth, -0.30f },
    { "brittle",    Warmth, -0.34f },
    { "icy",        Warmth, -0.32f },

    // Vintage drift
    { "vintage",    VintageDrift,  0.38f },
    { "retro",      VintageDrift,  0.34f },
    { "tape",       VintageDrift,  0.40f },
    { "cassette",   VintageDrift,  0.42f },
    { "worn",       VintageDrift,  0.36f },
    { "dusty",      VintageDrift,  0.34f },
    { "lofi",       VintageDrift,  0.40f },
    { "lo-fi",      VintageDrift,  0.40f },
    { "detuned",    VintageDrift,  0.38f },
    { "warped",     VintageDrift,  0.40f },
    { "imperfect",  VintageDrift,  0.32f },
    { "aged",       VintageDrift,  0.34f },
    { "nostalgic",  VintageDrift,  0.34f },
    { "drift",      VintageDrift,  0.36f },
    { "drifting",   VintageDrift,  0.36f },
    { "analog",     VintageDrift,  0.26f },
    { "analogue",   VintageDrift,  0.26f },
    { "hazy",       VintageDrift,  0.26f },
    { "modern",     VintageDrift, -0.34f },
    { "surgical",   VintageDrift, -0.38f },
    { "precise",    VintageDrift, -0.34f },
    { "hi-fi",      VintageDrift, -0.32f },
    { "hifi",       VintageDrift, -0.32f },

    // Air & texture
    { "airy",       AirTexture,  0.38f },
    { "air",        AirTexture,  0.34f },
    { "breathy",    AirTexture,  0.38f },
    { "breath",     AirTexture,  0.34f },
    { "hazy",       AirTexture,  0.30f },
    { "dusty",      AirTexture,  0.32f },
    { "noisy",      AirTexture,  0.40f },
    { "noise",      AirTexture,  0.38f },
    { "textured",   AirTexture,  0.32f },
    { "texture",    AirTexture,  0.28f },
    { "vinyl",      AirTexture,  0.36f },
    { "whisper",    AirTexture,  0.34f },
    { "mist",       AirTexture,  0.30f },
    { "misty",      AirTexture,  0.30f },
    { "vapor",      AirTexture,  0.30f },
    { "frosty",     AirTexture,  0.30f },
    { "wind",       AirTexture,  0.34f },
    { "grainy",     AirTexture,  0.32f },
    { "grain",      AirTexture,  0.28f },
    { "pure",       AirTexture, -0.32f },
    { "solid",      AirTexture, -0.22f },

    // Sub weight
    { "sub",          WeightSub,  0.44f },
    { "sub-bass",     WeightSub,  0.46f },
    { "bass",         WeightSub,  0.38f },
    { "deep",         WeightSub,  0.34f },
    { "low",          WeightSub,  0.30f },
    { "rumbling",     WeightSub,  0.40f },
    { "rumble",       WeightSub,  0.38f },
    { "booming",      WeightSub,  0.38f },
    { "heavy",        WeightSub,  0.30f },
    { "foundational", WeightSub,  0.28f },
    { "pounding",     WeightSub,  0.32f },
    { "light",        WeightSub, -0.30f },
    { "airy",         WeightSub, -0.22f },
    { "high",         WeightSub, -0.28f },
    { "delicate",     WeightSub, -0.24f },
    { "thin",         WeightSub, -0.32f },

    // Sustain length
    { "pad",        SustainLength,  0.38f },
    { "drone",      SustainLength,  0.44f },
    { "sustained",  SustainLength,  0.36f },
    { "endless",    SustainLength,  0.44f },
    { "infinite",   SustainLength,  0.44f },
    { "long",       SustainLength,  0.30f },
    { "wash",       SustainLength,  0.36f },
    { "soaring",    SustainLength,  0.30f },
    { "cinematic",  SustainLength,  0.28f },
    { "ambient",    SustainLength,  0.34f },
    { "short",      SustainLength, -0.36f },
    { "pluck",      SustainLength, -0.38f },
    { "plucky",     SustainLength, -0.38f },
    { "staccato",   SustainLength, -0.40f },
    { "quick",      SustainLength, -0.32f },
    { "blip",       SustainLength, -0.40f },
    { "stab",       SustainLength, -0.32f },
    { "percussive", SustainLength, -0.36f },

    // Resonance character
    { "acid",       ResonanceChar,  0.44f },
    { "squelchy",   ResonanceChar,  0.42f },
    { "squelch",    ResonanceChar,  0.42f },
    { "resonant",   ResonanceChar,  0.38f },
    { "resonance",  ResonanceChar,  0.36f },
    { "vocal",      ResonanceChar,  0.32f },
    { "nasal",      ResonanceChar,  0.32f },
    { "rubbery",    ResonanceChar,  0.34f },
    { "whistling",  ResonanceChar,  0.36f },
    { "screaming",  ResonanceChar,  0.40f },
    { "singing",    ResonanceChar,  0.28f },
    { "liquid",     ResonanceChar,  0.28f },
    { "flat",       ResonanceChar, -0.32f },
    { "gentle",     ResonanceChar, -0.18f },
    { "subtle",     ResonanceChar, -0.18f },
};

bool isNegator (const juce::String& word) noexcept
{
    return word == "not" || word == "no" || word == "without" || word == "less" || word == "never";
}

float intensityMultiplier (const juce::String& word) noexcept
{
    if (word == "very" || word == "ultra" || word == "super" || word == "extremely" || word == "deeply")
        return 1.45f;
    if (word == "slightly" || word == "subtle" || word == "barely" || word == "mildly" || word == "softly")
        return 0.55f;
    return 1.0f;
}

std::uint32_t hashPrompt (const juce::String& normalized) noexcept
{
    std::uint32_t h = 2166136261u;
    const auto utf8 = normalized.toRawUTF8();
    for (const char* p = utf8; *p != '\0'; ++p)
    {
        h ^= static_cast<std::uint8_t> (*p);
        h *= 16777619u;
    }
    return h;
}

float microJitter (std::uint32_t& rng) noexcept
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    const float u = static_cast<float> (rng & 0x00ffffffu) / 16777215.0f;
    return (u - 0.5f) * 0.08f; // +/- 0.04 deterministic nuance
}

float lerp (float a, float b, float t) noexcept
{
    return a + (b - a) * juce::jlimit (0.0f, 1.0f, t);
}

juce::String formatAxis (const char* label, float val)
{
    return juce::String (label) + " " + juce::String (val, 2);
}

} // namespace

PromptPatchResult PromptInterpreter::interpret (const juce::String& rawPrompt)
{
    PromptPatchResult result;
    const juce::String trimmed = rawPrompt.trim();

    if (trimmed.isEmpty())
    {
        result.valid   = false;
        result.summary = "ENTER ABSTRACT SONIC DESCRIPTORS (E.G. WARM, DARK, WIDE, DRIFT, PUNCH)";
        return result;
    }

    const juce::String lower = trimmed.toLowerCase();

    // Tokenize while preserving hyphenated descriptors like "lo-fi" or "sub-bass".
    juce::StringArray tokens;
    juce::String current;
    for (int i = 0; i < lower.length(); ++i)
    {
        const auto ch = lower[i];
        const bool isWordChar = juce::CharacterFunctions::isLetterOrDigit (ch) || ch == '-';
        if (isWordChar)
        {
            current += ch;
        }
        else if (current.isNotEmpty())
        {
            tokens.add (current);
            current.clear();
        }
    }
    if (current.isNotEmpty())
        tokens.add (current);

    std::array<float, kNumAxes> axes {};
    axes.fill (0.5f);

    int matchedTerms = 0;
    bool pendingNegate = false;
    float pendingIntensity = 1.0f;
    int modifierDecay = 0;

    for (const auto& token : tokens)
    {
        if (isNegator (token))
        {
            pendingNegate = true;
            modifierDecay = 2;
            continue;
        }

        const float mult = intensityMultiplier (token);
        if (mult != 1.0f)
        {
            pendingIntensity = mult;
            modifierDecay = 2;
            continue;
        }

        bool tokenMatched = false;
        for (const auto& entry : kLexicon)
        {
            if (token == entry.token)
            {
                const float sign = pendingNegate ? -0.85f : 1.0f;
                axes[entry.axis] += entry.delta * sign * pendingIntensity;
                tokenMatched = true;
            }
        }

        if (tokenMatched)
        {
            ++matchedTerms;
            pendingNegate = false;
            pendingIntensity = 1.0f;
            modifierDecay = 0;
        }
        else if (modifierDecay > 0)
        {
            --modifierDecay;
            if (modifierDecay == 0)
            {
                pendingNegate = false;
                pendingIntensity = 1.0f;
            }
        }
    }

    // Apply deterministic subtle hash-based variation so distinct descriptions
    // always produce unique, reproducible original configurations.
    std::uint32_t rng = hashPrompt (lower);
    for (std::size_t i = 0; i < kNumAxes; ++i)
    {
        const float jitterScale = matchedTerms > 0 ? 1.0f : 3.2f;
        axes[i] = juce::jlimit (0.0f, 1.0f, axes[i] + microJitter (rng) * jitterScale);
    }

    const float rich   = axes[HarmonicRichness];
    const float dens   = axes[TonalDensity];
    const float width  = axes[StereoWidth];
    const float punch  = axes[TransientSharpness];
    const float move   = axes[ModulationMovement];
    const float sat    = axes[Saturation];
    const float space  = axes[SpatialDepth];
    const float bright = axes[Brightness];
    const float warm   = axes[Warmth];
    const float drift  = axes[VintageDrift];
    const float air    = axes[AirTexture];
    const float sub    = axes[WeightSub];
    const float len    = axes[SustainLength];
    const float res    = axes[ResonanceChar];

    // Derive oscillator waveform pairing from harmonic/warmth/saturation profile.
    int osc1Wave = 1; // Saw default
    if (rich < 0.30f && warm > 0.55f)
        osc1Wave = 0; // Sine
    else if (rich < 0.45f)
        osc1Wave = 3; // Tri
    else if (res > 0.62f || (sat > 0.68f && bright < 0.52f))
        osc1Wave = 2; // Square
    else
        osc1Wave = 1; // Saw

    int osc2Wave = 0; // Sine
    if (rich > 0.68f)
        osc2Wave = 1; // Saw
    else if (bright > 0.68f && warm < 0.48f)
        osc2Wave = 2; // Square
    else if (warm > 0.58f || drift > 0.55f)
        osc2Wave = 3; // Tri
    else
        osc2Wave = 0; // Sine

    int osc2Semi = 0;
    if (sub > 0.66f && bright < 0.50f)
        osc2Semi = -12;
    else if (bright > 0.72f && sub < 0.46f)
        osc2Semi = 12;
    else if (dens > 0.72f && rich > 0.58f && drift > 0.55f)
        osc2Semi = 7; // Subtle fifth harmonic body

    const float oscMix = juce::jlimit (0.10f, 0.85f, lerp (0.20f, 0.62f, dens * 0.6f + air * 0.4f));

    const int unisonVoices = juce::jlimit (1, 4,
        static_cast<int> (std::lround (lerp (1.0f, 4.0f, dens * 0.70f + width * 0.30f))));

    const float unisonDetune = juce::jlimit (0.0f, 48.0f,
        lerp (1.5f, 38.0f, drift * 0.55f + dens * 0.30f + move * 0.15f));

    const float stereoSpread = juce::jlimit (0.0f, 1.0f,
        lerp (0.0f, 0.98f, width * 0.75f + space * 0.25f));

    const float subLevel   = juce::jlimit (0.0f, 0.95f, lerp (0.0f, 0.88f, sub * 0.78f + warm * 0.22f));
    const float noiseLevel = juce::jlimit (0.0f, 0.45f, lerp (0.0f, 0.34f, air * 0.65f + drift * 0.35f));

    // Envelope shaped by transient sharpness and sustain length.
    const float attackRaw  = lerp (1.45f, 0.002f, std::pow (punch, 0.58f));
    const float ampAttack  = juce::jlimit (0.001f, 3.2f, attackRaw * lerp (1.0f, 1.45f, len * 0.5f));
    const float ampDecay   = juce::jlimit (0.04f, 3.5f, lerp (0.10f, 1.85f, len * 0.65f + (1.0f - punch) * 0.35f));
    const float ampSustain = juce::jlimit (0.0f, 1.0f, lerp (0.08f, 0.94f, len * 0.72f + (1.0f - punch) * 0.28f));
    const float ampRelease = juce::jlimit (0.03f, 4.8f, lerp (0.08f, 2.80f, len * 0.55f + space * 0.45f));

    // Filter shaped exponentially by brightness, warmth, and sub focus.
    const float cutoffNorm   = juce::jlimit (0.0f, 1.0f,
        0.50f + (bright - 0.5f) * 0.88f - (sub - 0.5f) * 0.32f - (warm - 0.5f) * 0.20f);
    const float filterCutoff = juce::jlimit (90.0f, 16500.0f, 110.0f * std::pow (140.0f, cutoffNorm));
    const float filterRes    = juce::jlimit (0.04f, 0.92f, lerp (0.08f, 0.84f, res * 0.75f + sat * 0.15f + (1.0f - warm) * 0.10f));
    const float filterDrive  = juce::jlimit (0.0f, 0.95f, lerp (0.02f, 0.82f, sat * 0.68f + warm * 0.32f));
    const float filterEnvAmt = juce::jlimit (-0.6f, 0.95f,
        lerp (-0.15f, 0.88f, punch * 0.65f + res * 0.25f + (1.0f - bright) * 0.10f));

    // LFO modulation
    int lfoWave = 0; // Sine
    if (drift > 0.60f)
        lfoWave = 2; // Smooth random drift
    else if (punch > 0.62f && move > 0.55f)
        lfoWave = 1; // Tri

    int lfoTarget = 0; // Cutoff
    if (drift > 0.64f && move > 0.55f)
        lfoTarget = 2; // Both cutoff + pitch drift
    else if (drift > 0.68f && bright > 0.50f)
        lfoTarget = 1; // Pitch drift

    const float lfoRate  = juce::jlimit (0.08f, 11.0f,
        lerp (0.12f, 7.5f, move * 0.72f + (1.0f - len) * 0.28f) * (lfoWave == 2 ? 0.55f : 1.0f));
    const float lfoDepth = juce::jlimit (0.0f, 0.85f,
        lerp (0.02f, 0.72f, move * 0.65f + drift * 0.35f));

    // FX chain
    const float fxDistort = juce::jlimit (0.0f, 0.88f, lerp (0.0f, 0.78f, sat * 0.82f + (rich - 0.5f) * 0.18f));
    const float fxChorus  = juce::jlimit (0.0f, 0.92f, lerp (0.0f, 0.84f, width * 0.45f + drift * 0.35f + dens * 0.20f));
    const float fxDelayTime     = juce::jlimit (0.09f, 0.78f, lerp (0.16f, 0.58f, len * 0.55f + space * 0.45f));
    const float fxDelayFeedback = juce::jlimit (0.0f, 0.74f, lerp (0.05f, 0.62f, space * 0.75f + move * 0.25f));
    const float fxDelayMix      = juce::jlimit (0.0f, 0.72f, lerp (0.0f, 0.56f, space * 0.78f + air * 0.22f));
    const float fxReverbSize    = juce::jlimit (0.10f, 0.98f, lerp (0.12f, 0.94f, space * 0.78f + len * 0.22f));
    const float fxReverbMix     = juce::jlimit (0.0f, 0.80f, lerp (0.0f, 0.68f, space * 0.82f + air * 0.18f));

    // Slight output trim when dense/saturated so patches remain gain-staged in REAPER.
    const float masterGain = juce::jlimit (0.55f, 0.92f, lerp (0.86f, 0.64f, dens * 0.45f + sat * 0.55f));

    result.valid = true;
    result.assignments = {
        { params::kOsc1Wave,       static_cast<float> (osc1Wave) },
        { params::kOsc2Wave,       static_cast<float> (osc2Wave) },
        { params::kOscMix,         oscMix },
        { params::kOsc2Semi,       static_cast<float> (osc2Semi) },
        { params::kUnisonVoices,   static_cast<float> (unisonVoices) },
        { params::kUnisonDetune,   unisonDetune },
        { params::kStereoSpread,   stereoSpread },
        { params::kSubLevel,       subLevel },
        { params::kNoiseLevel,     noiseLevel },
        { params::kAmpAttack,      ampAttack },
        { params::kAmpDecay,       ampDecay },
        { params::kAmpSustain,     ampSustain },
        { params::kAmpRelease,     ampRelease },
        { params::kFilterCutoff,   filterCutoff },
        { params::kFilterRes,      filterRes },
        { params::kFilterDrive,    filterDrive },
        { params::kFilterEnvAmt,   filterEnvAmt },
        { params::kLfoRate,        lfoRate },
        { params::kLfoDepth,       lfoDepth },
        { params::kLfoTarget,      static_cast<float> (lfoTarget) },
        { params::kLfoWave,        static_cast<float> (lfoWave) },
        { params::kFxDistort,      fxDistort },
        { params::kFxChorus,       fxChorus },
        { params::kFxDelayTime,    fxDelayTime },
        { params::kFxDelayFeedback,fxDelayFeedback },
        { params::kFxDelayMix,     fxDelayMix },
        { params::kFxReverbSize,   fxReverbSize },
        { params::kFxReverbMix,    fxReverbMix },
        { params::kMasterGain,     masterGain }
    };

    const juce::String modeTag = matchedTerms > 0
        ? ("PARSED " + juce::String (matchedTerms) + " CUES // ")
        : "TEXTURE SEED // ";

    result.summary = modeTag
        + formatAxis ("WARM",   warm)   + " | "
        + formatAxis ("BRIGHT", bright) + " | "
        + formatAxis ("DENS",   dens)   + " | "
        + formatAxis ("DRIFT",  drift)  + " | "
        + formatAxis ("SAT",    sat)    + " | "
        + formatAxis ("SPACE",  space)  + " | "
        + formatAxis ("PUNCH",  punch);

    return result;
}

} // namespace sythesize
