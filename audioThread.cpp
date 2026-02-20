#include <pulse/simple.h>       //PulseAudio simple API
#include <pulse/error.h>        //PulseAudio error handling
#include <iostream>
#include "visualizer.h"

void audioThread() {
    // PulseAudio configuration
    pa_sample_spec ss;
    ss.format = PA_SAMPLE_FLOAT32LE;  // 32-bit float samples
    ss.channels = 2;                   // stereo
    ss.rate = 44100;                   // 44.1kHz sample rate
    
    int error;
    // Connect to PulseAudio monitor (captures system audio output)
    pa_simple *s = pa_simple_new(
        NULL,                          // default server
        "AudioVisualizer",             // application name
        PA_STREAM_RECORD,              // recording stream
        NULL,                          // default device (monitor)
        "capture",                     // stream description
        &ss,                           // sample spec
        NULL,                          // default channel map
        NULL,                          // default buffering attributes
        &error
    );
    
    if (!s) {
        std::cerr << "PulseAudio error: " << pa_strerror(error) << std::endl;
        return;
    }
    
    std::cout << "Audio capture started" << std::endl;
    
    const int CHUNK_SIZE = 512;     //number of samples to read per chunk
    float samples[CHUNK_SIZE * 2];  // stereo
    
    while (running) {
        // Read audio samples from PulseAudio
        if (pa_simple_read(s, samples, sizeof(samples), &error) < 0) {
            std::cerr << "PulseAudio read error: " << pa_strerror(error) << std::endl;
            break;
        }
        
        // Push samples into ring buffer (mono mix)
        std::lock_guard<std::mutex> lock(bufferMutex);
        for (int i = 0; i < CHUNK_SIZE; i++) {
            float mono = (samples[i*2] + samples[i*2+1]) / 2.0f;  // mix stereo to mono
            audioBuffer[writePos] = mono;
            writePos = (writePos + 1) % BUFFER_SIZE;
        }
    }
    
    pa_simple_free(s);
    std::cout << "Audio capture stopped" << std::endl;
}
