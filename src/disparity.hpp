#pragma once

#include <opencv2/core.hpp>

#include <filesystem>

namespace sgbm
{

struct SgbmParameters
{
    int minDisparity{0};
    int numDisparities{64};
    int blockSize{5};
};

cv::Mat computeDisparity(const cv::Mat& leftImage, const cv::Mat& rightImage, const SgbmParameters& parameters);
void saveDisparityPreview(const cv::Mat& disparity, const SgbmParameters& parameters, const std::filesystem::path& pathToFile);

}
