#pragma once
#include <BinaryData.h>
#include <cstddef>

struct PadConfig
{
    // BinaryData pointers (set by loadBinaryData())
    const void* data    = nullptr;
    int         size    = 0;

    const char* name;       // display name
    int         midiNote;   // MIDI note 36–69
    int         chokeGroup; // -1 = no choke, 0–7 = group index

    // ALS-baked defaults
    float defaultVolume;    // dB
    float defaultVelScale;  // 0–1
    float defaultPan;       // -1..+1
    int   defaultTranspose; // semitones
    int   defaultFinetune;  // cents
};

// 34-entry manifest.  Order matches MIDI note assignment 36–69.
// BinaryData names: JUCE replaces non-alphanum with '_'.
static inline PadConfig makePadManifest()
{
    // Defined as an array below — this function is unused; see getPads().
    return {};
}

static inline const PadConfig* getPads(int& count)
{
    // clang-format off
    static PadConfig pads[] = {
        // name                midiNote  choke  vol(dB)  vel     pan   xp  fine  data/size filled at runtime
        { nullptr, 0, "BD1 Decay1",  36,  5, -12.0f, 0.797f,  0.0f, 0, 0 },
        { nullptr, 0, "BD1 Decay3",  37,  5, -12.0f, 0.797f,  0.0f, 0, 0 },
        { nullptr, 0, "BD2 Decay1",  38,  5, -12.0f, 0.797f,  0.0f, 0, 0 },
        { nullptr, 0, "BD2 Decay2",  39,  5, -12.0f, 0.797f,  0.0f, 0, 0 },
        { nullptr, 0, "BD2 Decay3",  40,  5, -12.0f, 0.797f,  0.0f, 0, 0 },
        { nullptr, 0, "BD3 Decay3",  41,  5, -12.0f, 0.797f,  0.0f, 0, 0 },
        { nullptr, 0, "BD4 Decay1",  42,  5, -12.0f, 0.805f,  0.0f, 0, 0 },
        { nullptr, 0, "BD4 Decay4",  43,  5, -12.0f, 0.797f,  0.0f, 0, 0 },
        { nullptr, 0, "SN2 Snap1",   44,  6, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "SN3 Snap2",   45,  6,  -7.3f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "SN4 Snap3",   46,  6, -12.4f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "SN4 Snap4",   47,  6, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "Handclap2",   48, -1, -12.0f, 0.688f,  0.0f, 0, 0 },
        { nullptr, 0, "SnHC1",       49, -1, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "SnHC4",       50, -1, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "CH1",         51,  0, -12.0f, 0.602f,  0.0f, 0, 0 },
        { nullptr, 0, "CH2",         52,  0, -12.0f, 0.602f,  0.0f, 0, 0 },
        { nullptr, 0, "OH Decay1",   53,  0, -12.0f, 0.602f,  0.0f, 0, 0 },
        { nullptr, 0, "OH Decay4",   54,  0, -12.0f, 0.602f,  0.0f, 0, 0 },
        { nullptr, 0, "OH+CH",       55,  0, -12.0f, 0.602f,  0.0f, 0, 0 },
        { nullptr, 0, "Claves",      56,  7, -14.1f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "CowBell",     57, -1, -13.5f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "Maracas",     58, -1, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "RimShot",     59,  7, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "TriggerZap",  60, -1, -12.0f, 0.758f,  0.0f, 0, 0 },
        { nullptr, 0, "HiConga",     61,  4, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "MidConga",    62,  3, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "LowConga",    63,  2, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "HiTom",       64,  4, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "MidTom",      65,  3, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "LowTom",      66,  2, -12.0f, 0.750f,  0.0f, 0, 0 },
        { nullptr, 0, "Cymbal1 D1",  67,  1, -12.0f, 0.531f,  0.0f, 0, 0 },
        { nullptr, 0, "Cymbal2 D3",  68,  1, -12.0f, 0.531f,  0.0f, 0, 0 },
        { nullptr, 0, "Cymbal4 D4",  69,  1, -12.0f, 0.531f,  0.0f, 0, 0 },
    };
    // clang-format on

    // Fill BinaryData pointers once
    static bool loaded = false;
    if (!loaded)
    {
        loaded = true;

        // Map BinaryData variable names to pad indices (same order as manifest)
        struct BinEntry { const void* d; int s; };
        static const BinEntry bins[] = {
            { BinaryData::BD_tone_1_decay_1_2_wav,    BinaryData::BD_tone_1_decay_1_2_wavSize    },
            { BinaryData::BD_tone_1_decay_3_2_wav,    BinaryData::BD_tone_1_decay_3_2_wavSize    },
            { BinaryData::BD_tone_2_decay_1_2_wav,    BinaryData::BD_tone_2_decay_1_2_wavSize    },
            { BinaryData::BD_tone_2_decay_2_wav,      BinaryData::BD_tone_2_decay_2_wavSize      },
            { BinaryData::BD_tone_2_decay_3_2_wav,    BinaryData::BD_tone_2_decay_3_2_wavSize    },
            { BinaryData::BD_tone_3_decay_3_2_wav,    BinaryData::BD_tone_3_decay_3_2_wavSize    },
            { BinaryData::BD_tone_4_decay_1_2_wav,    BinaryData::BD_tone_4_decay_1_2_wavSize    },
            { BinaryData::BD_tone_4_decay_4_2_wav,    BinaryData::BD_tone_4_decay_4_2_wavSize    },
            { BinaryData::SN_tone_2_snap_1_2_wav,     BinaryData::SN_tone_2_snap_1_2_wavSize     },
            { BinaryData::SN_tone_3_snap_2_2_wav,     BinaryData::SN_tone_3_snap_2_2_wavSize     },
            { BinaryData::SN_tone_4_snap_3_2_wav,     BinaryData::SN_tone_4_snap_3_2_wavSize     },
            { BinaryData::SN_tone_4_snap_4_2_wav,     BinaryData::SN_tone_4_snap_4_2_wavSize     },
            { BinaryData::Handclap_2_2_wav,           BinaryData::Handclap_2_2_wavSize           },
            { BinaryData::SnHandclap_1_2_wav,         BinaryData::SnHandclap_1_2_wavSize         },
            { BinaryData::SnHandclap_4_2_wav,         BinaryData::SnHandclap_4_2_wavSize         },
            { BinaryData::ClosedHat_1_2_wav,          BinaryData::ClosedHat_1_2_wavSize          },
            { BinaryData::ClosedHat_2_2_wav,          BinaryData::ClosedHat_2_2_wavSize          },
            { BinaryData::OpenHat_decay_1_2_wav,      BinaryData::OpenHat_decay_1_2_wavSize      },
            { BinaryData::OpenHat_decay_4_2_wav,      BinaryData::OpenHat_decay_4_2_wavSize      },
            { BinaryData::Oh_Ch_2_wav,                BinaryData::Oh_Ch_2_wavSize                },
            { BinaryData::Claves_2_wav,               BinaryData::Claves_2_wavSize               },
            { BinaryData::CowBell_2_wav,              BinaryData::CowBell_2_wavSize              },
            { BinaryData::Maracas_2_wav,              BinaryData::Maracas_2_wavSize              },
            { BinaryData::RimShot_2_wav,              BinaryData::RimShot_2_wavSize              },
            { BinaryData::TriggerZap_2_wav,           BinaryData::TriggerZap_2_wavSize           },
            { BinaryData::HiConga_3_2_wav,            BinaryData::HiConga_3_2_wavSize            },
            { BinaryData::MidConga_3_2_wav,           BinaryData::MidConga_3_2_wavSize           },
            { BinaryData::LowConga_3_2_wav,           BinaryData::LowConga_3_2_wavSize           },
            { BinaryData::HiTom_2_2_wav,              BinaryData::HiTom_2_2_wavSize              },
            { BinaryData::MidTom_3_2_wav,             BinaryData::MidTom_3_2_wavSize             },
            { BinaryData::LowTom_3_2_wav,             BinaryData::LowTom_3_2_wavSize             },
            { BinaryData::Cymbal_tone_1_decay_1_2_wav,BinaryData::Cymbal_tone_1_decay_1_2_wavSize},
            { BinaryData::Cymbal_tone_2_decay_3_2_wav,BinaryData::Cymbal_tone_2_decay_3_2_wavSize},
            { BinaryData::Cymbal_tone_4_decay_4_2_wav,BinaryData::Cymbal_tone_4_decay_4_2_wavSize},
        };

        for (int i = 0; i < 34; ++i)
        {
            pads[i].data = bins[i].d;
            pads[i].size = bins[i].s;
        }
    }

    count = 34;
    return pads;
}
