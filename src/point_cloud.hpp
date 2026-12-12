#pragma once

#include "calibration.hpp"

#include <opencv2/core.hpp>

#include <filesystem>
#include <vector>

namespace sgbm
{

struct ColoredPoint
{
    cv::Point3f position{};
    cv::Vec3b color{};
};

using PointCloud = std::vector<ColoredPoint>;

PointCloud createPointCloud(const cv::Mat& disparity, const cv::Mat& leftImage, const CameraCalibration& calibration, const int minDisparity);
void savePointCloudToPly(const PointCloud& pointCloud, const std::filesystem::path& pathToFile);

}
