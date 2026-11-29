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
