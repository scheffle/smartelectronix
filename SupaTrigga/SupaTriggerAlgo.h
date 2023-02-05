
#pragma once

#include "SupaTriggerCommon.h"

#include <cmath>

//------------------------------------------------------------------------
namespace SmartElectronix {

//------------------------------------------------------------------------
struct FFXTimeInfo
{
	bool isValid;

	// always valid
	double samplePos; // current location in samples
	double sampleRate;

	bool tempoIsValid; // kVstTempoValid
	double tempo; // in beats/minute
	double tempoBPS; // in beats/second
	double numSamplesInBeat; // number of samples in 1 beat

	bool ppqPosIsValid; // kVstPpqPosValid
	double ppqPos; // 1 ppq = 1 MIDI beat (primary note division value)

	bool barsIsValid; // kVstBarsValid
	double barStartPos; // last bar start position, in ppq, relative to ppqPos

	bool timeSigIsValid; // kVstTimeSigValid
	int32_t timeSigNumerator; // time signature
	int32_t timeSigDenominator;

	bool samplesToNextBarIsValid;
	double numSamplesToNextBar;

	bool cyclePosIsValid; // kVstCyclePosValid
	double cycleStartPos; // in terms of ppq
	double cycleEndPos; // in terms of ppq

	bool playbackChanged; // kVstTransportChanged
	bool playbackIsOccuring; // kVstTransportPlaying
	bool cycleIsActive; // kVstTransportCycleActive
};

//------------------------------------------------------------------------
template <typename FloatT>
struct SupaTriggerAlgo
{
	SupaTriggerAlgo (SupaTriggerParameters& parameters) : parameters (parameters)
	{
		std::fill (leftBuffer.begin (), leftBuffer.end (), 0.);
		std::fill (rightBuffer.begin (), rightBuffer.end (), 0.);
		randomize ();
		    srand( (unsigned)time( NULL ) );

	}

	void setupProcess (FloatT sampleRate, uint32_t maxBlockSize) { this->sampleRate = sampleRate; }

	FFXTimeInfo& getTimeInfo () { return timeInfo; }

	using StereoBuffer = std::array<FloatT*, 2>;
	void process (StereoBuffer inputs, StereoBuffer outputs, size_t numSamples)
	{
		FloatT* in1 = inputs[0];
		FloatT* in2 = inputs[1];

		// if not playing, or if no timeinfo, return

		if (!(timeInfo.isValid && timeInfo.playbackIsOccuring && timeInfo.tempoIsValid &&
		      timeInfo.timeSigIsValid && timeInfo.samplesToNextBarIsValid))
		{
			positionInMeasure = 0xffffffff;

			for (uint32_t i = 0; i < (uint32_t)numSamples; i++)
			{
				outputs[0][i] = in1[i];
				outputs[1][i] = in2[i];
			}

			return;
		}

		// rediculous tempo :-)
		if (timeInfo.tempo < 20)
			return;

		double samplesInMeasureDouble =
		    std::ceil (timeInfo.numSamplesInBeat * timeInfo.timeSigNumerator /
		               (timeInfo.timeSigDenominator / 4.0));
		uint32_t samplesInMeasure = (uint32_t)samplesInMeasureDouble;

		// if someone hit 'play' or 'stop' recalc...
		if (timeInfo.playbackChanged)
		{
			positionInMeasure =
			    (uint32_t)std::floor (samplesInMeasureDouble - timeInfo.numSamplesToNextBar);

			if (positionInMeasure >= samplesInMeasure)
				positionInMeasure = samplesInMeasure - 1;
		}

		// some variables we need
		uint32_t granularityTmp =
		    (uint32_t) (parameters[SupaTriggerParam::Granularity] * (BITSLIDES + 0.5f));
		uint32_t granularityMaskTmp = 0xffffffff << (BITSLIDES - granularityTmp);
		uint32_t numSamplesToNextBar = (uint32_t)ceil (timeInfo.numSamplesToNextBar);

		FloatT speedDiff = (FloatT)std::exp (
		    std::log (0.01) /
		    (((1.f - parameters[SupaTriggerParam::Speed]) + 0.01f) * sampleRate * 4.f));

		for (uint32_t i = 0; i < (uint32_t)numSamples; i++)
		{
			// reset the position if we're at a bar-border
			if (i == numSamplesToNextBar || positionInMeasure >= leftBuffer.size ())
				positionInMeasure = 0;

			leftBuffer[positionInMeasure] = in1[i];
			rightBuffer[positionInMeasure] = in2[i];

			uint32_t sliceIndex =
			    ((positionInMeasure * MAXSLIDES) / samplesInMeasure) & granularityMask;

			if (instantRepeat && sliceIndex != 0)
				sequencer[sliceIndex].offset =
				    (sequencer[(sliceIndex - 1) & granularityMaskTmp].offset +
				     (sliceIndex - ((sliceIndex - 1) & granularityMaskTmp))) &
				    granularityMask;

			uint32_t displacement = sequencer[sliceIndex].offset & granularityMask;

			if (granularityMaskTmp != granularityMask)
			{
				// calculate the slice index with the new mask
				uint32_t sliceIndexTmp =
				    (((positionInMeasure)*MAXSLIDES) / samplesInMeasure) & granularityMaskTmp;

				// on a new slice!
				if ((granularityTmp < granularity && sliceIndex == 0) ||
				    (granularityTmp > granularity && sliceIndexTmp == 0) ||
				    (sliceIndex == 0 && sliceIndexTmp == 0))
				{
					granularityMask = granularityMaskTmp;
					granularity = granularityTmp;
					sliceIndex = sliceIndexTmp;

					displacement = sequencer[sliceIndex].offset & granularityMask;
				}
			}

			if (sliceIndex != previousSliceIndex)
			{
				// on a new slice!
				instantRepeat = parameters[SupaTriggerParam::InstantRepeat] > 0.5f;
				instantReverse = parameters[SupaTriggerParam::InstantReverse] > 0.5;
				instantSlow = parameters[SupaTriggerParam::InstantSpeed] > 0.5f;

				previousSliceIndex = sliceIndex;
			}

			// gain calculation!
			{
				uint32_t sliceIndexFar =
				    ((((positionInMeasure + FADETIME) % samplesInMeasure) * MAXSLIDES) /
				     samplesInMeasure) &
				    granularityMask;
				uint32_t displacementFar = sequencer[sliceIndexFar].offset & granularityMask;
				bool reverseFar = sequencer[sliceIndexFar].reverse;

				FloatT targetGain = 1.f;

				if (sequencer[sliceIndex].silence)
					targetGain = 0.f;

				if (displacementFar != displacement ||
				    positionInMeasure + FADETIME > samplesInMeasure ||
				    reverseFar != sequencer[sliceIndex].reverse)
					targetGain = 0.f;

				gain = fadeCoeff * gain + (1.f - fadeCoeff) * targetGain;
			}

			if ((sequencer[sliceIndex].reverse || instantReverse) &&
			    displacement != 0) // we can't reverse a slice that is NOW
			{
				if (!(sequencer[sliceIndex].stop || instantSlow))
				{
					uint32_t sliceSize = samplesInMeasure >> granularity;
					uint32_t sliceStart = (positionInMeasure / sliceSize) * sliceSize;
					uint32_t sliceDiff = positionInMeasure - sliceStart;

					uint32_t sliceEnd = (sliceStart + sliceSize) - sliceDiff;
					uint32_t difference = (displacement * samplesInMeasure) / MAXSLIDES;
					uint32_t bufferIndex = difference <= sliceEnd ? sliceEnd - difference : 0;

					outputs[0][i] = leftBuffer[bufferIndex] * gain;
					outputs[1][i] = rightBuffer[bufferIndex] * gain;

					first = true;
				}
				else
				{
					if (first)
					{
						uint32_t sliceSize = samplesInMeasure >> granularity;
						uint32_t sliceStart = (positionInMeasure / sliceSize) * sliceSize;
						uint32_t sliceDiff = positionInMeasure - sliceStart;
						uint32_t sliceEnd = (sliceStart + sliceSize) - sliceDiff;
						uint32_t difference = (displacement * samplesInMeasure) / MAXSLIDES;

						// position might be negative!!
						position = (FloatT)(difference <= sliceEnd ? sliceEnd - difference : 0);
						speed = 1.f / speedDiff;
						first = false;
					}

					speed *= speedDiff;
					position -= speed;

					if (position < 0.f)
						position = 0.f;

					uint32_t bufferIndex = (uint32_t)std::floor (position);
					FloatT alpha = position - bufferIndex;

					outputs[0][i] = hermiteInverse (leftBuffer.data (), bufferIndex, alpha) * gain;
					outputs[1][i] = hermiteInverse (rightBuffer.data (), bufferIndex, alpha) * gain;
				}
			}
			else
			{
				if (!(sequencer[sliceIndex].stop || instantSlow) || displacement == 0)
				{
					uint32_t difference = (displacement * samplesInMeasure) / MAXSLIDES;
					uint32_t bufferIndex =
					    positionInMeasure > difference ? positionInMeasure - difference : 0;

					outputs[0][i] = leftBuffer[bufferIndex] * gain;
					outputs[1][i] = rightBuffer[bufferIndex] * gain;

					first = true;
				}
				else
				{
					if (first)
					{
						// uint32_t sliceSize = samplesInMeasure >> granularity;
						// uint32_t sliceStart = (positionInMeasure / sliceSize) * sliceSize;

						position = (FloatT)((positionInMeasure) -
						                   (displacement * samplesInMeasure) / MAXSLIDES);
						speed = 1.f / speedDiff;
						first = false;
					}

					speed *= speedDiff;
					position += speed;

					uint32_t bufferIndex = (uint32_t)std::floor (position);
					FloatT alpha = position - bufferIndex;

					outputs[0][i] = hermiteInverse (leftBuffer.data (), bufferIndex, alpha) * gain;
					outputs[1][i] = hermiteInverse (rightBuffer.data (), bufferIndex, alpha) * gain;
				}
			}

			positionInMeasure++;

			if (positionInMeasure >= samplesInMeasure)
			{
				randomize ();
				positionInMeasure = 0;
			}

			if (std::abs (gain) < 1e-10)
				gain = 0.f;
		}
	}

private:
	FloatT hermite (FloatT* wavetable, uint32_t nearest_sample, FloatT x) const
	{
		FloatT y0 = (nearest_sample == 0) ? 0.f : wavetable[nearest_sample - 1];
		FloatT y1 = wavetable[nearest_sample];
		FloatT y2 = wavetable[nearest_sample + 1];
		FloatT y3 = wavetable[nearest_sample + 2];

		// 4-point, 3rd-order Hermite (x-form)
		FloatT c0 = y1;
		FloatT c1 = 0.5f * (y2 - y0);
		FloatT c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
		FloatT c3 = 1.5f * (y1 - y2) + 0.5f * (y3 - y0);

		return ((c3 * x + c2) * x + c1) * x + c0;
	};

	FloatT hermiteInverse (FloatT* wavetable, uint32_t nearest_sample, FloatT x) const
	{
		FloatT y3 = (nearest_sample == 0) ? 0.f : wavetable[nearest_sample - 1];
		FloatT y2 = wavetable[nearest_sample];
		FloatT y1 = wavetable[nearest_sample + 1];
		FloatT y0 = wavetable[nearest_sample + 2];

		x = 1.f - x;

		// 4-point, 3rd-order Hermite (x-form)
		FloatT c0 = y1;
		FloatT c1 = 0.5f * (y2 - y0);
		FloatT c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
		FloatT c3 = 1.5f * (y1 - y2) + 0.5f * (y3 - y0);

		return ((c3 * x + c2) * x + c1) * x + c0;
	};

	void randomize ()
	{
		uint32_t granularityTmp =
		    (uint32_t) (parameters[SupaTriggerParam::Granularity] * (BITSLIDES + 0.5f));
		uint32_t granularityMaskTmp = 0xffffffff << (BITSLIDES - granularityTmp);

		for (uint32_t i = 0; i < MAXSLIDES; i++)
		{
			if ((rand () % 100) < parameters[SupaTriggerParam::ProbRearrange] * 101.f)
			{
				if ((rand () % 100) < parameters[SupaTriggerParam::ProbRepeat] * 101.f)
				{
					if (i != 0)
						sequencer[i].offset = (sequencer[(i - 1) & granularityMaskTmp].offset +
						                       (i - ((i - 1) & granularityMaskTmp))) &
						                      granularityMask;
					else
						sequencer[i].offset = 0;
				}
				else
					sequencer[i].offset = (i * (rand () % MAXSLIDES)) / MAXSLIDES;
			}
			else
			{
				sequencer[i].offset = 0;
			}

			if ((rand () % 100) < parameters[SupaTriggerParam::ProbReverse] * 100.f &&
			    sequencer[i].offset > 0)
				sequencer[i].reverse = true;
			else
				sequencer[i].reverse = false;

			if ((rand () % 100) < parameters[SupaTriggerParam::ProbSpeed] * 101.f)
				sequencer[i].stop = true;
			else
				sequencer[i].stop = false;

			if ((rand () % 100) < parameters[SupaTriggerParam::ProbSilence] * 101.f)
				sequencer[i].silence = true;
			else
				sequencer[i].silence = false;

			// make sure that:
			// if a slice coincides with the current slice, reverse is not true
		}
	}

private:
	static constexpr auto NUMBERIO = 2;
	static constexpr auto MAXSIZE = 2000000;
	static constexpr auto BITSLIDES = 7;
	static constexpr auto MAXSLIDES = (1 << BITSLIDES);
	static constexpr auto FADETIME = 150;

	struct GlitchParams
	{
		uint32_t offset {0};
		bool reverse {false};
		bool stop {false};
		bool silence {false};
	};

	FFXTimeInfo timeInfo {};

	uint32_t positionInMeasure {0};
	uint32_t previousSliceIndex {0xffffffff};

	std::array<FloatT, MAXSIZE> leftBuffer;
	std::array<FloatT, MAXSIZE> rightBuffer;

	GlitchParams sequencer[MAXSLIDES];

	uint32_t granularityMask {0};
	uint32_t granularity {0};

	const FloatT fadeCoeff {static_cast<FloatT> (std::exp (std::log (0.01) / FADETIME))};

	FloatT gain {0.};
	FloatT speed {0.};
	FloatT position {0.};
	bool first {true};

	bool instantReverse {false};
	bool instantSlow {false};
	bool instantRepeat {false};

	FloatT sampleRate {44100.};
	SupaTriggerParameters& parameters;
};

using SupaTriggerAlgoFloat = SupaTriggerAlgo<float>;
using SupaTriggerAlgoDouble = SupaTriggerAlgo<double>;

//------------------------------------------------------------------------
} // SmartElectronix
