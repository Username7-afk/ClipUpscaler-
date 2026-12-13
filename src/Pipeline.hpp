#include <string>
#include <filesystem>
#include "Runner.hpp"
#include <cstdio>
#include "XorStr.hpp"

enum class ExportPreset{
    TikTokOptimal,
    MaxQuality
};

class VideoPipeline{
    public:
    static double getVideoFps(const std::string &input_path)
{
    std::string cmd = XOR("bin\\ffprobe.exe -v error -select_streams v:0 -show_entries stream=r_frame_rate -of default=noprint_wrappers=1:nokey=1 \"") + input_path + XOR("\"");
    FILE *fp = _popen(cmd.c_str(), "r");
    char buffer[64]{};
    if(!fp)
    {
        return 30.0;
    }
    fgets(buffer, sizeof(buffer), fp);
    _pclose(fp);
    std::string fps = buffer;
    size_t slash = fps.find('/');
    if(slash != std::string::npos)
    {
        return std::stod(fps.substr(0, slash)) / std::stod(fps.substr(slash + 1));
    }
    if(fps.empty())
    {
        return 30.0;
    }
    else{
        return std::stod(fps);
    }
}
    static bool process(const std::string &inputPath, const std::string &outputPath, int target_fps, bool upscale4K, ExportPreset preset)
    {
        std::error_code ec;
        if(!std::filesystem::exists(inputPath))
        {
            return false;
        }
        std::filesystem::remove_all("temp_in", ec);
        std::filesystem::remove_all("temp_out", ec);
        std::filesystem::remove_all("temp_audio", ec);
        std::filesystem::create_directories("temp_in");
        std::filesystem::create_directories("temp_out");
        std::filesystem::create_directories("temp_audio");
        std::string extractframes = XOR("bin\\ffmpeg.exe -y -i \"") + inputPath + XOR("\" temp_in/frame_%08d.png");
        std::string extractAudio = XOR("bin\\ffmpeg.exe -y -i \"") + inputPath + XOR("\" -vn -c:a aac -b:a 192k temp_audio/audio.aac");
        ProcessRunner::Run(extractAudio);
        if(ProcessRunner::Run(extractframes) != 0)
        {
            return false;
        }
        int count = 0;
        for(auto a : std::filesystem::directory_iterator("temp_in"))
        {
            count++;
        }
        if(upscale4K)
        {
            std::filesystem::remove_all("temp_up", ec);
            std::filesystem::create_directories("temp_up");
            std::string runUpscale = XOR("bin\\realesrgan-ncnn-vulkan.exe -i temp_in -o temp_up -m bin/models -n realesr-animevideov3 -s 4");
            if(ProcessRunner::Run(runUpscale) != 0)
            {
                return false;
            }
            std::filesystem::remove_all("temp_in", ec);
            std::filesystem::rename("temp_up", "temp_in", ec);
        }
        std::string runRife = XOR("bin\\rife-ncnn-vulkan.exe -i temp_in -o temp_out -m bin/rife-v4.6 ");
        if(ProcessRunner::Run(runRife) != 0)
        {
            return false;
        }
        double fps = getVideoFps(inputPath);
        int currentMultiPlier = 2;
        while(fps * currentMultiPlier < target_fps - 1.0)
        {
            std::filesystem::remove_all("temp_in", ec);
            std::filesystem::rename("temp_out", "temp_in", ec);
            std::filesystem::create_directories("temp_out");
            if(ProcessRunner::Run(runRife) != 0)
            {
                return false;
            }
            currentMultiPlier *= 2;
        }
        int count3 = 0;
        for(auto c : std::filesystem::directory_iterator("temp_out"))
        {
            count3++;
        }
        int outFps = fps * count3 / count;
        std::string audioFlag = std::filesystem::exists("temp_audio/audio.aac") ? XOR("-i temp_audio/audio.aac -c:a aac -b:a 192k ") : "";

        std::string bitrateFlags = (preset == ExportPreset::TikTokOptimal)
        ? ("-b:v 10M -maxrate 14M -bufsize 20M ")
        : ("-b:v 25M -maxrate 35M -bufsize 50M ");

        std::string buildVideo = ("bin\\ffmpeg.exe -y -framerate " + std::to_string(outFps) +
        " -i temp_out/%08d.png " + audioFlag +
        "-c:v h264_nvenc -preset p7 -profile:v high " + bitrateFlags +
        "-vf \"unsharp=5:5:0.5:5:5:0.0\" "
        "-colorspace bt709 -color_primaries bt709 -color_trc bt709 -pix_fmt yuv420p "
        "-movflags +faststart \"" + outputPath + "\"");


        if(ProcessRunner::Run(buildVideo) != 0)
        {
            return false;
        }
        std::filesystem::remove_all("temp_in", ec);
        std::filesystem::remove_all("temp_out", ec);
        std::filesystem::remove_all("temp_audio", ec);
        std::filesystem::remove_all("temp_up", ec);
        return true;
    }
};