#pragma once
#include <Geode/Geode.hpp>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <atomic>
#include <string>
#include <cstdio>

class RenderEngine {
public:
    static RenderEngine& get();

    bool isRecording() const { return m_recording.load(); }
    void startRecording();
    void stopRecording();
    void onSimulationStep(cocos2d::CCNode* targetScene, double simDelta);

private:
    RenderEngine() = default;
    ~RenderEngine();

    std::string findFfmpegBinary() const;
    void captureFrame(cocos2d::CCNode* targetScene);
    void encoderLoop();

    std::atomic<bool> m_recording{false};
    std::atomic<bool> m_stopRequested{false};
    double m_frameAccumulator = 0.0;

    int m_width = 1920;
    int m_height = 1080;
    int m_fps = 60;

    FILE* m_ffmpegPipe = nullptr;
    std::thread m_encoderThread;
    mutable std::mutex m_queueMutex;
    std::condition_variable m_cv;
    std::queue<std::vector<uint8_t>> m_frameQueue;
    std::vector<uint8_t> m_flipBuffer;
    std::vector<uint8_t> m_readBuffer;
};