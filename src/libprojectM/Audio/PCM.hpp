/**
 * @file PCM.hpp
 * @brief Takes sound data from the outside, analyzes it and hands it back out.
 *
 * Returns waveform and spectrum data, as well as relative beat detection values.
 **/

#pragma once

#include "Audio/AudioConstants.hpp"
#include "Audio/FrameAudioData.hpp"
#include "Audio/Loudness.hpp"
#include "Audio/MilkdropFFT.hpp"
#include "Audio/WaveformAligner.hpp"

#include <projectM-4/projectM_cxx_export.h>

#include <cstdint>
#include <cstdlib>
#include <mutex>


namespace libprojectM {
namespace Audio {

class PROJECTM_CXX_EXPORT PCM
{
public:
    /**
     * @brief Adds new interleaved floating-point PCM data to the buffer.
     * Left channel is expected at offset 0, right channel at offset 1. Other channels are ignored.
     * @param samples The buffer to be added
     * @param channels The number of channels in the input data.
     * @param count The amount of samples in the buffer
     */
    void Add(const float* samples, uint32_t channels, size_t count);

    /**
     * @brief Adds new mono unsigned 8-bit PCM data to the storage
     * Left channel is expected at offset 0, right channel at offset 1. Other channels are ignored.
     * @param samples The buffer to be added
     * @param channels The number of channels in the input data.
     * @param count The amount of samples in the buffer
     */
    void Add(const uint8_t* samples, uint32_t channels, size_t count);

    /**
     * @brief Adds new mono signed 16-bit PCM data to the storage
     * Left channel is expected at offset 0, right channel at offset 1. Other channels are ignored.
     * @param samples The buffer to be added
     * @param channels The number of channels in the input data.
     * @param count The amount of samples in the buffer
     */
    void Add(const int16_t* samples, uint32_t channels, size_t count);

    /**
     * @brief Updates the internal audio data values for rendering the next frame.
     * This method must only be called once per frame, as it does some temporal blending
     * and alignments using the previous frame(s) as reference. This function will perform:
     * - Passing the waveform data into the spectrum analyzer
     * - Aligning waveforms to a best-fit match to the previous frame to produce a calmer waveform shape.
     * - Calculating the bass/mid/treb values and their attenuated (time-smoothed) versions.
     *
     * @param secondsSinceLastFrame Time passed since rendering the last frame. Basically 1.0/FPS.
     * @param frame Frames rendered since projectM was started.
     */
    void UpdateFrameAudioData(double secondsSinceLastFrame, uint32_t frame);

    /**
     * @brief Returns a class holding a copy of the current frame audio data.
     * @return A FrameAudioData class with waveform, spectrum and other derived values.
     */
    auto GetFrameAudioData() const -> FrameAudioData;

    /**
     * @brief Sets the beat sensitivity applied to the beat detection values.
     *
     * The bass, mid, treb and vol values and their attenuated variants returned by GetFrameAudioData()
     * keep 1.0 as their neutral value, and their deviation from 1.0 is multiplied by this value. 1.0 passes
     * the detected values through unchanged, lower values make presets react less to the audio, with 0.0
     * removing any reaction (all values stay at 1.0), and higher values exaggerate it.
     *
     * The value is clamped to the range [0.0, 2.0]. NaN is ignored and keeps the current value.
     *
     * @param sensitivity The new beat sensitivity.
     */
    void SetBeatSensitivity(float sensitivity);

    /**
     * @brief Returns the beat sensitivity applied to the beat detection values.
     * @return The current beat sensitivity, in the range [0.0, 2.0].
     */
    auto GetBeatSensitivity() const -> float;

    static constexpr float MinBeatSensitivity{0.0f}; //!< Lowest allowed beat sensitivity, removing any reaction to beats.
    static constexpr float MaxBeatSensitivity{2.0f}; //!< Highest allowed beat sensitivity.

private:
    template<
        int signalAmplitude,
        int signalOffset,
        typename SampleType>
    void AddToBuffer(const SampleType* samples, uint32_t channel, size_t sampleCount);

    /**
     * Updates FFT data
     */
    void UpdateSpectrum(const WaveformBuffer& waveformData, SpectrumBuffer& spectrumData);

    /**
     * Copies data out of the circular input buffer into the per-frame waveform buffer.
     */
    void CopyNewWaveformData(const WaveformBuffer& source, WaveformBuffer& destination);

    std::mutex m_pcmMutex; //!< Protects the circular input buffer from concurrent access.

    // External input buffer
    WaveformBuffer m_inputBufferL{0.f}; //!< Circular buffer for left-channel PCM data.
    WaveformBuffer m_inputBufferR{0.f}; //!< Circular buffer for right-channel PCM data.
    size_t m_start{0};                  //!< Circular buffer start index.

    // Frame waveform data
    WaveformBuffer m_waveformL{0.f}; //!< Left-channel waveform data, aligned. Only the first WaveformSamples number of samples are valid.
    WaveformBuffer m_waveformR{0.f}; //!< Right-channel waveform data, aligned. Only the first WaveformSamples number of samples are valid.

    // Frame spectrum data
    SpectrumBuffer m_spectrumL{0.f}; //!< Left-channel spectrum data.
    SpectrumBuffer m_spectrumR{0.f}; //!< Right-channel spectrum data.

    MilkdropFFT m_fft{WaveformSamples, SpectrumSamples, true}; //!< Spectrum analyzer instance.

    // Alignment data
    WaveformAligner m_alignL; //!< Left-channel waveform alignment.
    WaveformAligner m_alignR; //!< Left-channel waveform alignment.

    // Frame beat detection values
    Loudness m_bass{Loudness::Band::Bass};       //!< Beat detection/volume for the "bass" band.
    Loudness m_middles{Loudness::Band::Middles}; //!< Beat detection/volume for the "middles" band.
    Loudness m_treble{Loudness::Band::Treble};   //!< Beat detection/volume for the "treble" band.

    float m_beatSensitivity{1.0f}; //!< Multiplier applied to the beat detection values' deviation from 1.0.
};

} // namespace Audio
} // namespace libprojectM
