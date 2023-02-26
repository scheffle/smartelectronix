
#pragma once

#include "../vst3/paramdesc.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include <array>
#include <cmath>
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createMadshiftaProcessor (void*);
Steinberg::FUnknown* createMadshiftaController (void*);

static DECLARE_UID (MadshiftaProcessorUID, 0x7E694D74, 0x488748C4, 0x8CB2519E, 0x3CB835D7);
static DECLARE_UID (MadshiftaControllerUID, 0x93E1F230, 0xFD094FAB, 0xBDE11FB5, 0x9E4950B8);

//------------------------------------------------------------------------
struct Madshifta
{
	static constexpr int32_t TuneMin = -24;
	static constexpr int32_t TuneMax = 24;
	static constexpr int32_t NumMidi = 128;

	static int32_t rootKeyScaled (double value)
	{
		return ((int32_t)std::round (((value) * (double) (NumMidi - (TuneMax - TuneMin)))) -
		        TuneMin);
	}

	static int32_t tuneScaled (double value)
	{
		return (int32_t)std::round (((value) * (double) (TuneMax - TuneMin)) + (double)TuneMin);
	}

	static int32_t fineTuneScaled (double value) { return (int32_t)(((value)*200.0) - 100.0); }
};

//------------------------------------------------------------------------
enum class MadshiftaParam
{
	Tune,
	Fine,
	DelayLen,
	DelayFB,
	Cutoff,
	Resonance,
	FType,
	OutVol,
	DryWet,
	Root,
	MMode,

	Bypass,

	Count
};
using MadshiftaParameters = VST3::EnumArray<VST3::SmoothParameter, MadshiftaParam>;

//------------------------------------------------------------------------
inline constexpr size_t asIndex (MadshiftaParam param)
{
	return static_cast<size_t> (param);
}

//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 2> MidiModeStrings = {u"back", u"hold"};

//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 2> FilterTypeStrings = {u"lowpass", u"highpass"};

//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 128> MidiNoteNameStrings = {
    u"C-1", u"C#-1", u"D-1", u"D#-1", u"E-1", u"F-1", u"F#-1", u"G-1", u"G#-1", u"A-1", u"A#-1",
    u"B-1", u"C 0",  u"C#0", u"D 0",  u"D#0", u"E 0", u"F 0",  u"F#0", u"G 0",  u"G#0", u"A 0",
    u"A#0", u"B 0",  u"C 1", u"C#1",  u"D 1", u"D#1", u"E 1",  u"F 1", u"F#1",  u"G 1", u"G#1",
    u"A 1", u"A#1",  u"B 1", u"C 2",  u"C#2", u"D 2", u"D#2",  u"E 2", u"F 2",  u"F#2", u"G 2",
    u"G#2", u"A 2",  u"A#2", u"B 2",  u"C 3", u"C#3", u"D 3",  u"D#3", u"E 3",  u"F 3", u"F#3",
    u"G 3", u"G#3",  u"A 3", u"A#3",  u"B 3", u"C 4", u"C#4",  u"D 4", u"D#4",  u"E 4", u"F 4",
    u"F#4", u"G 4",  u"G#4", u"A 4",  u"A#4", u"B 4", u"C 5",  u"C#5", u"D 5",  u"D#5", u"E 5",
    u"F 5", u"F#5",  u"G 5", u"G#5",  u"A 5", u"A#5", u"B 5",  u"C 6", u"C#6",  u"D 6", u"D#6",
    u"E 6", u"F 6",  u"F#6", u"G 6",  u"G#6", u"A 6", u"A#6",  u"B 6", u"C 7",  u"C#7", u"D 7",
    u"D#7", u"E 7",  u"F 7", u"F#7",  u"G 7", u"G#7", u"A 7",  u"A#7", u"B 7",  u"C 8", u"C#8",
    u"D 8", u"D#8",  u"E 8", u"F 8",  u"F#8", u"G 8", u"G#8",  u"A 8", u"A#8",  u"B 8", u"C 9",
    u"C#9", u"D 9",  u"D#9", u"E 9",  u"F 9", u"F#9", u"G 9"};

//------------------------------------------------------------------------
static constexpr std::array<VST3::ParamDesc, asIndex (MadshiftaParam::Count)>
    madshiftaParameterDescriptions = {{
        {u"Tune", 0.5, {VST3::Range {Madshifta::TuneMin, Madshifta::TuneMax, 0, u"semitones"}}},
        {u"FineTune", 0.5, {VST3::Range {-100., 100., 0, u"cents"}}},
        {u"DelayLen", 0., {VST3::Range {0., 100., 0, u"%"}}},
        {u"DelayFB", 0., {VST3::Range {0., 100., 0, u"%"}}},
        {u"Cutoff", 0.98, {VST3::Range {0., 100., 0, u"%"}}},
        {u"Reso", 0., {VST3::Range {0., 100., 0, u"%"}}},
        {u"FltType", 0., {VST3::StepCount {1}}, FilterTypeStrings.data ()},
        {u"OutVol", 1., {VST3::Range {0., 100., 0, u"%"}}},
        {u"DryWet", 1., {VST3::Range {0., 100., 0, u"%"}}},
        {u"Root", 0.36, {VST3::StepCount {127}}, MidiNoteNameStrings.data ()},
        {u"MidiMode", 0., {VST3::StepCount {1}}, MidiModeStrings.data ()},
        {u"bypass", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
    }};

std::optional<MadshiftaParameters> loadMadshiftaState (Steinberg::IBStream* stream);
bool saveMadshiftaState (const MadshiftaParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix
