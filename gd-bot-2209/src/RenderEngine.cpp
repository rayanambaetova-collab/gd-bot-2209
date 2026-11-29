#include "RenderEngine.hpp"
#include "ModState.hpp"
#include <filesystem>
#include <algorithm>
#include <cstring>

namespace fs = std::filesystem;
using namespace geode::prelude;

RenderEngine& RenderEngine::get() {
    static RenderEngine instance;
    return instance;
}

RenderEngine::~RenderEngine() {
    stopRecording();
}

std::string RenderEngine::findFfmpegBinary() const {
    std::vector<fs::path> candidates;
    candidates.reserve(4);

    auto resDir = fs::path(Mod::get()->getResourcesDir());
    auto curDir = fs::path(fs::current_path());

    candidates.push_back(resDir / "ffmpeg" / "ffmpeg.exe");
    candidates.push_back(resDir / "ffmpeg" / "ffmpeg");
    candidates.push_back(curDir / "ffmpeg.exe");
    candidates.push_back(curDir / "ffmpeg");

    for (const auto& path : candidates) {
        std::error_code ec;
        if (fs::exists(path, ec)) {
            return path.string();
        }
    }
    return "ffmpeg";
}

void RenderEngine::startRecording() {
    if (m_recording.load()) return;

    auto& state = ModState::get();
    m_width = std::max(320, state.renderWidth);
    m_height = std::max(240, state.renderHeight);
    m_fps = std::max(15, state.renderFps);
    m_frameAccumulator = 0.0;

    fs::path outFile(state.outputPath);
    if (outFile.parent_path().empty()) {
        outFile = fs::current_path() / "renders" / outFile;
    }
    std::error_code ec;
    fs::create_directories(outFile.parent_path(), ec);

    std::string ffmpegExe = findFfmpegBinary();
    std::string cmd = "\"" + ffmpegExe + "\" -y -f rawvideo -pixel_format rgba "
        "-video_size " + std::to_string(m_width) + "x" + std::to_string(m_height) + " "
        "-framerate " + std::to_string(m_fps) + " -i pipe:0 "
        "-c:v " + state.videoCodec + " -crf " + std::to_string(state.crfOrBitrate) + " "
        "-pix_fmt yuv420p \"" + outFile.string() + "\"";

#ifdef _WIN32
    m_ffmpegPipe = _popen(cmd.c_str(), "wb");
#else
    m_ffmpegPipe = popen(cmd.c_str(), "w");
#endif

    if (!m_ffmpegPipe) {
        log::error("Failed to open FFmpeg pipe: {}", cmd);
        return;
    }

    size_t rgbaBytes = static_cast<size_t>(m_width) * static_cast<size_t>(m_height) * 4;
    m_readBuffer.resize(rgbaBytes);
    m_flipBuffer.resize(rgbaBytes);

    m_stopRequested.store(false);
    m_recording.store(true);
    m_encoderThread = std::thread(&RenderEngine::encoderLoop, this);
    log::info("Render started -> {}", outFile.string());
}

void RenderEngine::stopRecording() {
    if (!m_recording.load() && !m_ffmpegPipe) return;

    m_recording.store(false);
    m_stopRequested.store(true);
    m_cv.notify_all();

    if (m_encoderThread.joinable()) {
        m_encoderThread.join();
    }

    if (m_ffmpegPipe) {
#ifdef _WIN32
        _pclose(m_ffmpegPipe);
#else
        pclose(m_ffmpegPipe);
#endif
        m_ffmpegPipe = nullptr;
    }
    log::info("Render stopped");
}

void RenderEngine::captureFrame(CCNode* targetScene) {
    if (!targetScene || !m_recording.load()) return;

    auto* renderTex = CCRenderTexture::create(m_width, m_height, kCCTexture2DPixelFormat_RGBA8888);
    if (!renderTex) return;

    renderTex->beginWithClear(0.f, 0.f, 0.f, 1.f);
    targetScene->visit();

    glReadPixels(
        0, 0,
        m_width, m_height,
        GL_RGBA, GL_UNSIGNED_BYTE,
        m_readBuffer.data()
    );
    renderTex->end();

    const size_t rowBytes = static_cast<size_t>(m_width) * 4;
    for (int y = 0; y < m_height; ++y) {
        int srcRow = m_height - 1 - y;
        std::memcpy(
            m_flipBuffer.data() + static_cast<size_t>(y) * rowBytes,
            m_readBuffer.data() + static_cast<size_t>(srcRow) * rowBytes,
            rowBytes
        );
    }

    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        if (m_frameQueue.size() < 60) {
            m_frameQueue.push(m_flipBuffer);
        }
    }
    m_cv.notify_one();
}

void RenderEngine::encoderLoop() {
    while (true) {
        std::vector<uint8_t> frame;
        {
            std::unique_lock<std::mutex> lock(m_queueMutex);
            m_cv.wait(lock, [this] {
                return !m_frameQueue.empty() || m_stopRequested.load();
            });
            if (m_frameQueue.empty() && m_stopRequested.load()) {
                break;
            }
            frame = std::move(m_frameQueue.front());
            m_frameQueue.pop();
        }

        if (m_ffmpegPipe && !frame.empty()) {
            std::fwrite(frame.data(), 1, frame.size(), m_ffmpegPipe);
        }
    }
}

void RenderEngine::onSimulationStep(CCNode* targetScene, double simDelta) {
    if (!m_recording.load()) return;

    double targetFrameStep = 1.0 / static_cast<double>(std::max(15, m_fps));
    m_frameAccumulator += simDelta;

    while (m_frameAccumulator >= targetFrameStep) {
        m_frameAccumulator -= targetFrameStep;
        captureFrame(targetScene);
    }
}
