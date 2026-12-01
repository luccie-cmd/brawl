#include "data.h"

const CharDef CHARS[NCHARS] = {
    {ALDRIC, "ALDRIC", "The Oathsworn", "Balanced knight. Quick lights, honest heavies.", Weapon::Sword,
     7.4f, 6.4f, 1.5f, 1.0f, 16.5f, 2, 104, 100, 1.0f,
     {12, 4, 14, 6, 4.5f, 0.05f, 8, 3}, {26, 5, 22, 13, 7, 0.115f, 14, 6},
     0xaeb8c6, 0x3f4a5c, 0xe2b85a, 0x2a4f9a, 0x7fd4ff, 3, 3, 3},
    {HROKA, "HROKA", "Ashborn Reaver", "Hulking brute. Slow swings that end stocks.", Weapon::Axe,
     6.2f, 5.6f, 1.2f, 1.3f, 15.8f, 2, 112, 108, 1.25f,
     {14, 4, 16, 8, 5, 0.055f, 9, 2}, {32, 6, 26, 17, 8.5f, 0.13f, 17, 5},
     0x6f6660, 0x2d2724, 0xc96a2b, 0x8e1f1f, 0xff7a2a, 5, 2, 3},
    {ISOLDE, "ISOLDE", "Glaive of the Tide", "Agile duelist. Long reach, light frame.", Weapon::Glaive,
     8.2f, 7.0f, 1.8f, 0.85f, 17.5f, 2, 140, 96, 0.88f,
     {11, 4, 13, 5, 4, 0.045f, 7, 3}, {24, 5, 21, 11, 6.5f, 0.105f, 13, 7},
     0xd9e2e8, 0x4d6470, 0x5fd3c2, 0x1b6f74, 0xa6fff1, 2, 5, 5},
};

const StageDef STAGES[NSTAGES] = {
    {"ASHEN KEEP", "The walls burn at dusk", 7, Theme::Keep,
     -560, 0, 1120, 64, {{-430, -200, 250}, {180, -200, 250}, {-125, -385, 250}}, 3,
     -1350, 1350, -1050, 720, {{-280, -60}, {280, -60}},
     {0x120a22, 0x3d1838, 0x8a2e3b, 0xe8743b}, 0.5f, 0.8f, 150, 0xff9650, false,
     {0x4a1f38, 0x2e1428, 0x1a0b19}, 0xff6e3c, 260, 0x6a5458, 0xa58670, 0x1f121b, 0xff783c},
    {"FROSTSPIRE", "Moonlit summit of the north", 21, Theme::Frost,
     -500, 0, 1000, 64, {{-370, -215, 230}, {140, -215, 230}, {0, 0, 0}}, 2,
     -1300, 1300, -1050, 720, {{-250, -60}, {250, -60}},
     {0x040818, 0x0d1d42, 0x284a78, 0x7ea4c8}, 0.74f, 0.2f, 58, 0xd2e6ff, true,
     {0x40618a, 0x273f62, 0x13243e}, 0xaac8f0, 240, 0x7d8ea3, 0xeef6ff, 0x101a2a, 0x6496ff},
    {"SUNKEN TEMPLE", "Ruins beneath emerald falls", 99, Theme::Temple,
     -540, 0, 1080, 64, {{-470, -175, 215}, {255, -175, 215}, {-115, -330, 230}}, 3,
     -1350, 1350, -1050, 720, {{-270, -60}, {270, -60}},
     {0x05120d, 0x0e3327, 0x2b6a4d, 0xb6d98a}, 0.3f, 0.12f, 110, 0xe6ffbe, false,
     {0x22503e, 0x173c2e, 0x0b231b}, 0x96dcaa, 220, 0x6f7f63, 0x5f9a3a, 0x0e1a12, 0x64ffaa},
};
