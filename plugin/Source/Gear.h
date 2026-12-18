#pragma once
#include <juce_core/juce_core.h>

// Outboard gear catalog: well-known analog units sold at Vintage King / Sweetwater.
// Users put units on a channel's chain; preamps sit before the console, the rest between the
// console out and the interface input (insert or direct-out tracking chain).
// "custom:<name>" ids let users add anything not listed.
struct GearModel
{
    enum Type { preamp, channelStrip, eq, compressor, limiter, other };
    const char* id; const char* maker; const char* model; Type type; int channels;
};

inline const std::vector<GearModel>& gearCatalog()
{
    using T = GearModel::Type;
    static const std::vector<GearModel> g {
        // Mic preamps
        { "neve1073spx",  "AMS Neve", "1073SPX", T::preamp, 1 },
        { "neve1073dpx",  "AMS Neve", "1073DPX", T::preamp, 2 },
        { "neve1073lb",   "AMS Neve", "1073LB (500)", T::preamp, 1 },
        { "bae1073",      "BAE", "1073", T::preamp, 1 },
        { "bae1073mp",    "BAE", "1073MP", T::preamp, 1 },
        { "ha73",         "Heritage Audio", "HA73 Elite", T::preamp, 1 },
        { "wa73",         "Warm Audio", "WA73", T::preamp, 1 },
        { "wa412",        "Warm Audio", "WA-412", T::preamp, 4 },
        { "api512c",      "API", "512c (500)", T::preamp, 1 },
        { "api3124",      "API", "3124V", T::preamp, 4 },
        { "apia2d",       "API", "A2D", T::preamp, 2 },
        { "ua610",        "Universal Audio", "2-610", T::preamp, 2 },
        { "ua610solo",    "Universal Audio", "SOLO/610", T::preamp, 1 },
        { "tg2",          "Chandler Limited", "TG2", T::preamp, 2 },
        { "rnd511",       "Rupert Neve Designs", "Portico 511 (500)", T::preamp, 1 },
        { "rnd5024",      "Rupert Neve Designs", "Portico 5024", T::preamp, 4 },
        { "mp2nv",        "Great River", "MP-2NV", T::preamp, 2 },
        { "grace101",     "Grace Design", "m101", T::preamp, 1 },
        { "hv3c",         "Millennia", "HV-3C", T::preamp, 2 },
        { "isaone",       "Focusrite", "ISA One", T::preamp, 1 },
        { "isa428",       "Focusrite", "ISA428 MkII", T::preamp, 4 },
        { "sslvhd",       "Solid State Logic", "VHD+ (500)", T::preamp, 1 },
        { "sslpure",      "Solid State Logic", "PureDrive Quad", T::preamp, 4 },
        { "daking",       "Daking", "Mic Pre One", T::preamp, 1 },
        { "cranesong",    "Crane Song", "Flamingo", T::preamp, 2 },
        // Channel strips
        { "vt737",        "Avalon", "VT-737sp", T::channelStrip, 1 },
        { "voxbox",       "Manley", "VOXBOX", T::channelStrip, 1 },
        { "shelford",     "Rupert Neve Designs", "Shelford Channel", T::channelStrip, 1 },
        { "ssl6ch",       "Solid State Logic", "SiX CH (500)", T::channelStrip, 1 },
        { "sslrev4000",   "Solid State Logic", "Revival 4000", T::channelStrip, 1 },
        { "ssllmc",       "Solid State Logic", "E-Series Channel Strip (500)", T::channelStrip, 1 },
        { "la610",        "Universal Audio", "LA-610 MkII", T::channelStrip, 1 },
        { "isatwo",       "Focusrite", "ISA Two", T::channelStrip, 2 },
        { "redd",         "Chandler Limited", "REDD.47", T::preamp, 1 },
        // EQ
        { "eqp1a",        "Pulse Techniques", "EQP-1A", T::eq, 1 },
        { "eqpwa",        "Warm Audio", "EQP-WA", T::eq, 1 },
        { "massive",      "Manley", "Massive Passive", T::eq, 2 },
        { "api550a",      "API", "550A (500)", T::eq, 1 },
        { "api550b",      "API", "550B (500)", T::eq, 1 },
        { "api560",       "API", "560 (500)", T::eq, 1 },
        { "neve1084",     "AMS Neve", "1084", T::eq, 1 },
        { "neve1081",     "AMS Neve", "1081", T::eq, 1 },
        { "maageq4",      "Maag Audio", "EQ4 (500)", T::eq, 1 },
        { "ssleq",        "Solid State Logic", "E-Series EQ (500)", T::eq, 1 },
        { "curvebender",  "Chandler Limited", "Curve Bender", T::eq, 2 },
        { "ad2055",       "Avalon", "AD2055", T::eq, 2 },
        { "gml8200",      "GML", "8200", T::eq, 2 },
        { "clariphonic",  "Kush Audio", "Clariphonic", T::eq, 2 },
        { "pe1c",         "Tube-Tech", "PE 1C", T::eq, 1 },
        { "rnd551",       "Rupert Neve Designs", "551 (500)", T::eq, 1 },
        { "xfilter",      "elysia", "xfilter", T::eq, 2 },
        { "pultecmeq5",   "Pulse Techniques", "MEQ-5", T::eq, 1 },
        // Compressors
        { "ua1176",       "Universal Audio", "1176LN", T::compressor, 1 },
        { "ua1176ae",     "Universal Audio", "1176AE", T::compressor, 1 },
        { "la2a",         "Teletronix (UA)", "LA-2A", T::compressor, 1 },
        { "la3a",         "Universal Audio", "LA-3A", T::compressor, 1 },
        { "wa76",         "Warm Audio", "WA76", T::compressor, 1 },
        { "wa2a",         "Warm Audio", "WA-2A", T::compressor, 1 },
        { "distressor",   "Empirical Labs", "Distressor EL8", T::compressor, 1 },
        { "dbx160a",      "dbx", "160A", T::compressor, 1 },
        { "sslbus",       "Solid State Logic", "Bus Compressor", T::compressor, 2 },
        { "sslbuscl",     "Solid State Logic", "Bus Comp Classic", T::compressor, 2 },
        { "sslfusion",    "Solid State Logic", "Fusion", T::other, 2 },
        { "api2500",      "API", "2500+", T::compressor, 2 },
        { "api527",       "API", "527 (500)", T::compressor, 1 },
        { "neve33609",    "AMS Neve", "33609/N", T::compressor, 2 },
        { "neve2254",     "AMS Neve", "2254/R", T::compressor, 1 },
        { "varimu",       "Manley", "Variable Mu", T::compressor, 2 },
        { "shadowhills",  "Shadow Hills", "Mastering Compressor", T::compressor, 2 },
        { "cl1b",         "Tube-Tech", "CL 1B", T::compressor, 1 },
        { "tg1",          "Chandler Limited", "TG1 Limiter", T::compressor, 2 },
        { "mc77",         "Purple Audio", "MC77", T::compressor, 1 },
        { "xpressor",     "elysia", "xpressor", T::compressor, 2 },
        { "drawmer1968",  "Drawmer", "1968", T::compressor, 2 },
        { "smartc2",      "Smart Research", "C2", T::compressor, 2 },
        { "phoenix",      "Thermionic Culture", "Phoenix", T::compressor, 2 },
        { "optofet",      "Rupert Neve Designs", "OptoFET", T::compressor, 2 },
        { "rndmbp",       "Rupert Neve Designs", "Portico II Master Buss Processor", T::compressor, 2 },
        { "dist500",      "Empirical Labs", "Distressor (500)", T::compressor, 1 },
        { "terra",        "Ex Machina Soundworks", "Terra", T::compressor, 2 },
        // Limiters
        { "slam",         "Manley", "SLAM!", T::limiter, 2 },
        { "bettermaker",  "Bettermaker", "Mastering Limiter", T::limiter, 2 },
        { "fatso",        "Empirical Labs", "FATSO Jr.", T::limiter, 2 },
        { "dbx902",       "dbx", "902 De-Esser (500)", T::limiter, 1 },
        // Other: effects and tone
        { "h3000",        "Eventide", "H3000 Factory", T::other, 2 },
        { "h9000",        "Eventide", "H9000", T::other, 2 },
        { "pcm96",        "Lexicon", "PCM96", T::other, 2 },
        { "bricasti",     "Bricasti Design", "M7", T::other, 2 },
        { "spaceecho",    "Roland", "RE-201 Space Echo", T::other, 1 },
        { "sansamp",      "Tech 21", "SansAmp RBI", T::other, 1 },
        { "di",           "Radial", "J48 DI", T::preamp, 1 },
    };
    return g;
}

// Look up a catalog unit; null for unknown ids (including custom ones).
inline const GearModel* findGear (const juce::String& id)
{
    for (auto& m : gearCatalog()) if (id == m.id) return &m;
    return nullptr;
}

// What a chain entry shows: "UA 1176LN" style for catalog units, the typed text for custom ones.
inline juce::String gearName (const juce::String& id)
{
    if (id.startsWith ("custom:")) return id.fromFirstOccurrenceOf ("custom:", false, false);
    if (auto* m = findGear (id)) return juce::String (m->model);
    return id;
}

inline bool gearIsPreamp (const juce::String& id)
{
    auto* m = findGear (id);
    return m != nullptr && (m->type == GearModel::preamp || m->type == GearModel::channelStrip); // front-end gear, before the console
}

inline const char* gearTypeName (GearModel::Type t)
{
    switch (t)
    {
        case GearModel::preamp: return "Preamps & DIs";
        case GearModel::channelStrip: return "Channel strips";
        case GearModel::eq: return "EQ";
        case GearModel::compressor: return "Compressors";
        case GearModel::limiter: return "Limiters & de-essers";
        default: return "Effects & other";
    }
}
