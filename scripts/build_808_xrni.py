#!/usr/bin/env python3
"""
build_808_xrni.py — Build dist/Smackos808Simulator.xrni from ALS + WAV sources.

Zero external dependencies (stdlib only).
Parses the Ableton .als (gzip XML) for per-pad values, reads WAV frame counts,
then writes a Renoise 3.5 .xrni (ZIP with Instrument.xml + embedded WAVs).
"""

import gzip
import math
import os
import wave
import xml.etree.ElementTree as ET
import zipfile

# ---------------------------------------------------------------------------
# Paths
# ---------------------------------------------------------------------------
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(SCRIPT_DIR)
SAMPLES_DIR = os.path.join(
    REPO_ROOT,
    "resources",
    "Smackos808simJuniorGnomeVersion",
    "Samples",
    "Imported",
)
ALS_PATH = os.path.join(
    REPO_ROOT,
    "resources",
    "Smackos808simJuniorGnomeVersion",
    "Smackos808simJuniorGnomeVersion.als",
)
DIST_DIR = os.path.join(REPO_ROOT, "dist")
OUT_PATH = os.path.join(DIST_DIR, "Smackos808Simulator.xrni")

# ---------------------------------------------------------------------------
# Fixed pad manifest (index → filename, display name, MIDI note)
# Ordered per the plan; MIDI 36 = C-2 in Renoise notation.
# ---------------------------------------------------------------------------
PAD_MANIFEST = [
    ("BD tone 1 decay 1-2.wav",     "BD1 Decay1",  36),
    ("BD tone 1 decay 3-2.wav",     "BD1 Decay3",  37),
    ("BD tone 2 decay 1-2.wav",     "BD2 Decay1",  38),
    ("BD tone 2 decay 2.wav",       "BD2 Decay2",  39),
    ("BD tone 2 decay 3-2.wav",     "BD2 Decay3",  40),
    ("BD tone 3 decay 3-2.wav",     "BD3 Decay3",  41),
    ("BD tone 4 decay 1-2.wav",     "BD4 Decay1",  42),
    ("BD tone 4 decay 4-2.wav",     "BD4 Decay4",  43),
    ("SN tone 2 snap 1-2.wav",      "SN2 Snap1",   44),
    ("SN tone 3 snap 2-2.wav",      "SN3 Snap2",   45),
    ("SN tone 4 snap 3-2.wav",      "SN4 Snap3",   46),
    ("SN tone 4 snap 4-2.wav",      "SN4 Snap4",   47),
    ("Handclap 2-2.wav",            "Handclap2",   48),
    ("SnHandclap 1-2.wav",          "SnHC1",       49),
    ("SnHandclap 4-2.wav",          "SnHC4",       50),
    ("ClosedHat 1-2.wav",           "CH1",         51),
    ("ClosedHat 2-2.wav",           "CH2",         52),
    ("OpenHat decay 1-2.wav",       "OH Decay1",   53),
    ("OpenHat decay 4-2.wav",       "OH Decay4",   54),
    ("Oh+Ch-2.wav",                 "OH+CH",       55),
    ("Claves-2.wav",                "Claves",      56),
    ("CowBell-2.wav",               "CowBell",     57),
    ("Maracas-2.wav",               "Maracas",     58),
    ("RimShot-2.wav",               "RimShot",     59),
    ("TriggerZap-2.wav",            "TriggerZap",  60),
    ("HiConga 3-2.wav",             "HiConga",     61),
    ("MidConga 3-2.wav",            "MidConga",    62),
    ("LowConga 3-2.wav",            "LowConga",    63),
    ("HiTom 2-2.wav",               "HiTom",       64),
    ("MidTom 3-2.wav",              "MidTom",      65),
    ("LowTom 3-2.wav",              "LowTom",      66),
    ("Cymbal tone 1 decay 1-2.wav", "Cymbal1 D1",  67),
    ("Cymbal tone 2 decay 3-2.wav", "Cymbal2 D3",  68),
    ("Cymbal tone 4 decay 4-2.wav", "Cymbal4 D4",  69),
]


# ---------------------------------------------------------------------------
# ALS parsing helpers
# ---------------------------------------------------------------------------

def get_float_event(simpler_elem, xpath):
    """Return the float value from the first FloatEvent child of an ALS param."""
    node = simpler_elem.find(xpath)
    if node is None:
        return None
    fe = node.find(".//ArrangerAutomation/Events/FloatEvent")
    return float(fe.get("Value")) if fe is not None else None


def db_to_linear(db):
    """Convert dB to linear amplitude (0–1 range clamped)."""
    return 10.0 ** (db / 20.0)


def parse_als(als_path):
    """Parse the .als file and return a dict mapping filename → per-pad params."""
    with gzip.open(als_path, "rb") as f:
        data = f.read()
    root = ET.fromstring(data)

    pad_data = {}  # filename → dict of params

    for pad in root.findall(".//DrumBranch"):
        simpler = pad.find(".//OriginalSimpler")
        if simpler is None:
            continue

        # Sample filename
        file_ref = simpler.find(
            ".//Player/MultiSampleMap/SampleParts/MultiSamplePart/SampleRef/FileRef/Name"
        )
        if file_ref is None:
            continue
        filename = file_ref.get("Value")

        # Choke group (from BranchInfo, not simpler)
        branch_info = pad.find("BranchInfo")
        choke_group = -1
        if branch_info is not None:
            choke_elem = branch_info.find("ChokeGroup")
            if choke_elem is not None:
                raw_choke = int(choke_elem.get("Value", "-1"))
                # ALS choke group 0 means "no choke" → map to Renoise -1
                choke_group = raw_choke - 1  # Renoise is 0-based, ALS 0=off,1-8=groups

        # Pitch
        transpose_key = get_float_event(simpler, ".//Pitch/TransposeKey") or 0.0
        transpose_fine = get_float_event(simpler, ".//Pitch/TransposeFine") or 0.0

        # Volume / pan
        vol_db = get_float_event(simpler, ".//VolumeAndPan/Volume")
        vol_db = vol_db if vol_db is not None else -12.0
        vol_linear = db_to_linear(vol_db)

        vel_scale = get_float_event(simpler, ".//VolumeAndPan/VolumeVelScale")
        vel_scale = vel_scale if vel_scale is not None else 0.75
        map_vel = vel_scale > 0.0

        panorama = get_float_event(simpler, ".//VolumeAndPan/Panorama") or 0.0
        # ALS Panorama: -1 (L) to +1 (R) → Renoise Panning: 0 (L) to 1 (R)
        panning = (panorama + 1.0) / 2.0

        pad_data[filename] = {
            "transpose": int(round(transpose_key)),
            "finetune": int(round(transpose_fine)),
            "volume": vol_linear,
            "panning": panning,
            "map_velocity_to_volume": map_vel,
            "mute_group": choke_group,
        }

    return pad_data


# ---------------------------------------------------------------------------
# WAV frame count
# ---------------------------------------------------------------------------

def wav_frame_count(wav_path):
    with wave.open(wav_path, "r") as w:
        return w.getnframes()


# ---------------------------------------------------------------------------
# Instrument.xml generator
# ---------------------------------------------------------------------------

SAMPLE_TEMPLATE = """\
      <Sample>
        <SelectedPresetName>Init</SelectedPresetName>
        <SelectedPresetLibrary>Bundled Content</SelectedPresetLibrary>
        <SelectedPresetIsModified>true</SelectedPresetIsModified>
        <Name>{name}</Name>
        <FileName>//File:SampleData/{zip_filename}</FileName>
        <Volume>{volume:.8f}</Volume>
        <Panning>{panning:.8f}</Panning>
        <Transpose>{transpose}</Transpose>
        <Finetune>{finetune}</Finetune>
        <BeatSyncIsActive>false</BeatSyncIsActive>
        <BeatSyncLines>16</BeatSyncLines>
        <OneShotTrigger>false</OneShotTrigger>
        <NewNoteAction>NoteOff</NewNoteAction>
        <Oversample>false</Oversample>
        <InterpolationMode>Cubic</InterpolationMode>
        <AutoSeek>false</AutoSeek>
        <AutoFade>true</AutoFade>
        <LoopMode>Off</LoopMode>
        <LoopRelease>false</LoopRelease>
        <LoopStart>0</LoopStart>
        <LoopEnd>{loop_end}</LoopEnd>
        <IsAlias>false</IsAlias>
        <MuteGroupIndex>{mute_group}</MuteGroupIndex>
        <ModulationSetIndex>-1</ModulationSetIndex>
        <DeviceChainIndex>-1</DeviceChainIndex>
        <Mapping>
          <Layer>Note-On Layer</Layer>
          <BaseNote>{note}</BaseNote>
          <NoteStart>{note}</NoteStart>
          <NoteEnd>{note}</NoteEnd>
          <MapKeyToPitch>false</MapKeyToPitch>
          <VelocityStart>0</VelocityStart>
          <VelocityEnd>127</VelocityEnd>
          <MapVelocityToVolume>{map_vel}</MapVelocityToVolume>
        </Mapping>
      </Sample>"""


def build_instrument_xml(pad_manifest, pad_data_by_file):
    """Return the Instrument.xml string."""

    sample_blocks = []
    for idx, (filename, display_name, midi_note) in enumerate(pad_manifest):
        wav_path = os.path.join(SAMPLES_DIR, filename)
        frames = wav_frame_count(wav_path)

        # ZIP entry filename: Sample00 (BD1 Decay1).wav
        zip_filename = f"Sample{idx:02d} ({display_name}).wav"

        params = pad_data_by_file.get(filename, {})
        transpose = params.get("transpose", 0)
        finetune = params.get("finetune", 0)
        volume = params.get("volume", db_to_linear(-12.0))
        panning = params.get("panning", 0.5)
        map_vel = "true" if params.get("map_velocity_to_volume", True) else "false"
        mute_group = params.get("mute_group", -1)

        sample_blocks.append(
            SAMPLE_TEMPLATE.format(
                name=display_name,
                zip_filename=zip_filename,
                volume=volume,
                panning=panning,
                transpose=transpose,
                finetune=finetune,
                loop_end=frames,
                mute_group=mute_group,
                note=midi_note,
                map_vel=map_vel,
            )
        )

    samples_xml = "\n".join(sample_blocks)

    return f"""<?xml version="1.0" encoding="UTF-8"?>
<RenoiseInstrument doc_version="31">
  <SelectedPresetName>Init</SelectedPresetName>
  <SelectedPresetLibrary>Bundled Content</SelectedPresetLibrary>
  <SelectedPresetIsModified>true</SelectedPresetIsModified>
  <Name>Smackos 808 Simulator</Name>
  <CopyIntoNewSampleNameCounter>0</CopyIntoNewSampleNameCounter>
  <CopyIntoNewInstrumentNameCounter>0</CopyIntoNewInstrumentNameCounter>
  <GlobalProperties>
    <Macro0><Value>0.0</Value><Visualization>Device only</Visualization><Name>Macro 1</Name><Mappings /></Macro0>
    <Macro1><Value>0.0</Value><Visualization>Device only</Visualization><Name>Macro 2</Name><Mappings /></Macro1>
    <Macro2><Value>0.0</Value><Visualization>Device only</Visualization><Name>Macro 3</Name><Mappings /></Macro2>
    <Macro3><Value>0.0</Value><Visualization>Device only</Visualization><Name>Macro 4</Name><Mappings /></Macro3>
    <Macro4><Value>0.0</Value><Visualization>Device only</Visualization><Name>Macro 5</Name><Mappings /></Macro4>
    <Macro5><Value>0.0</Value><Visualization>Device only</Visualization><Name>Macro 6</Name><Mappings /></Macro5>
    <Macro6><Value>0.0</Value><Visualization>Device only</Visualization><Name>Macro 7</Name><Mappings /></Macro6>
    <Macro7><Value>0.0</Value><Visualization>Device only</Visualization><Name>Macro 8</Name><Mappings /></Macro7>
  </GlobalProperties>
  <PluginGenerator>
    <IsActive>false</IsActive>
  </PluginGenerator>
  <MidiGenerator>
    <IsActive>false</IsActive>
  </MidiGenerator>
  <PhraseGenerator>
    <Phrases />
    <PhraseMap>
      <SelectedMappingIndex>-1</SelectedMappingIndex>
    </PhraseMap>
  </PhraseGenerator>
  <SampleGenerator>
    <Samples>
{samples_xml}
    </Samples>
    <SelectedSampleIndex>0</SelectedSampleIndex>
    <ModulationSets />
    <DeviceChains />
  </SampleGenerator>
  <ActiveGeneratorTab>SampleGenerator</ActiveGeneratorTab>
</RenoiseInstrument>
"""


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main():
    print(f"Parsing ALS: {ALS_PATH}")
    pad_data_by_file = parse_als(ALS_PATH)
    print(f"  {len(pad_data_by_file)} pads found in ALS")

    os.makedirs(DIST_DIR, exist_ok=True)

    print(f"Building: {OUT_PATH}")
    with zipfile.ZipFile(OUT_PATH, "w", compression=zipfile.ZIP_STORED) as zf:
        # Write Instrument.xml first
        xml_content = build_instrument_xml(PAD_MANIFEST, pad_data_by_file)
        zf.writestr("Instrument.xml", xml_content.encode("utf-8"))

        # Embed each WAV
        for idx, (filename, display_name, midi_note) in enumerate(PAD_MANIFEST):
            wav_path = os.path.join(SAMPLES_DIR, filename)
            zip_entry = f"SampleData/Sample{idx:02d} ({display_name}).wav"
            print(f"  [{idx:02d}] note={midi_note:3d}  {filename}")
            zf.write(wav_path, zip_entry)

    # Verify
    with zipfile.ZipFile(OUT_PATH) as zf:
        names = zf.namelist()
        root = ET.fromstring(zf.read("Instrument.xml"))
        samples = root.findall(".//SampleGenerator/Samples/Sample")

    wav_count = sum(1 for n in names if n.endswith(".wav"))
    print(f"\nVerification:")
    print(f"  ZIP entries : {len(names)} (1 XML + {wav_count} WAV)")
    print(f"  XML samples : {len(samples)}")
    assert len(samples) == 34, f"Expected 34 samples, got {len(samples)}"
    assert wav_count == 34, f"Expected 34 WAV files, got {wav_count}"
    print(f"\nOutput: {OUT_PATH}")
    print("Done.")


if __name__ == "__main__":
    main()
