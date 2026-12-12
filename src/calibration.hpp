#pragma once

#include <filesystem>

namespace sgbm
{

struct CameraCalibration
{
    double focalLength{0.0};
    double principalPointX{0.0};
    double principalPointY{0.0};
    double disparityOffset{0.0};
    double baseline{0.0};
    int maxDisparity{0};
};

CameraCalibration readCalibrationFile(const std::filesystem::path& pathToFile);

}
