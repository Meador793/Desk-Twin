#pragma once
#include <vector>

// Analog consoles over 12 channels, with the frame sizes their makers sell (from maker and retailer specs).
struct ConsoleModel { const char* maker; const char* model; std::vector<int> sizes; };

inline const std::vector<ConsoleModel>& consoleModels()
{
    static const std::vector<ConsoleModel> list {
        { "SSL", "Origin / Origin Evo", { 16, 32 } }, { "SSL", "Duality Fuse", { 24, 48, 72, 96 } }, { "SSL", "AWS 924 / 948", { 24 } }, { "SSL", "XL-Desk", { 16 } },
        { "AMS Neve", "Genesys Black", { 16, 24, 32, 40, 48, 56, 64 } }, { "AMS Neve", "8424", { 24 } },
        { "API", "1608-II", { 16, 32, 48 } }, { "API", "2448", { 24, 32, 40 } },
        { "Audient", "ASP8024-HE", { 24, 36, 48, 60, 72 } }, { "Audient", "ASP4816-HE", { 16 } },
        { "Rupert Neve Designs", "5088", { 16, 32, 48, 64, 80 } },
        { "Harrison", "32Classic", { 32, 48 } },
        { "Trident", "Series 88", { 16, 24, 32, 40, 48 } }, { "Trident", "78 Series", { 16, 24, 32 } }, { "Trident", "68", { 16, 24 } },
        { "Toft", "ATB", { 16, 24, 32 } },
        { "Soundcraft", "GB4", { 16, 24, 32, 40 } }, { "Soundcraft", "GB8", { 16, 24, 32, 40, 48 } }, { "Soundcraft", "Signature 22", { 22 } },
        { "Allen & Heath", "ZED-420", { 20 } }, { "Allen & Heath", "ZED-428", { 28 } }, { "Allen & Heath", "ZED-436", { 36 } }, { "Allen & Heath", "GL2800", { 24, 40 } },
        { "Mackie", "1604VLZ4", { 16 } }, { "Mackie", "1642VLZ4", { 16 } }, { "Mackie", "2404VLZ4", { 24 } }, { "Mackie", "3204VLZ4", { 32 } }, { "Mackie", "Onyx24", { 24 } },
        { "Yamaha", "MG16XU", { 16 } }, { "Yamaha", "MG20XU", { 20 } }, { "Yamaha", "MGP24X", { 24 } }, { "Yamaha", "MGP32X", { 32 } },
        { "Behringer", "Xenyx X2442USB", { 24 } }, { "Behringer", "Eurodesk SX2442FX", { 24 } }, { "Behringer", "Eurodesk SX3242FX", { 32 } }, { "Behringer", "Eurodesk MX2442A", { 20 } }
    };
    return list;
}
