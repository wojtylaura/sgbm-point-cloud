#include "disparity.hpp"

#include <opencv2/calib3d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace sgbm
{

cv::Mat computeDisparity(const cv::Mat& leftImage, const cv::Mat& rightImage, const SgbmParameters& parameters)
{
    const auto channelCount{leftImage.channels()};
    const auto blockArea{parameters.blockSize * parameters.blockSize};
    const auto smallDisparityChangePenalty{8 * channelCount * blockArea};
    const auto largeDisparityChangePenalty{32 * channelCount * blockArea};
    const auto maxLeftRightDifference{1};
    const auto preFilterCap{0};
    const auto uniquenessRatio{10};
    const auto speckleWindowSize{100};
    const auto speckleRange{2};

    auto stereoMatcher{cv::StereoSGBM::create(
        parameters.minDisparity,
        parameters.numDisparities,
        parameters.blockSize,
        smallDisparityChangePenalty,
        largeDisparityChangePenalty,
        maxLeftRightDifference,
        preFilterCap,
        uniquenessRatio,
        speckleWindowSize,
        speckleRange,
        cv::StereoSGBM::MODE_SGBM)};

    cv::Mat fixedPointDisparity;
    stereoMatcher->compute(leftImage, rightImage, fixedPointDisparity);

    cv::Mat disparity;
    fixedPointDisparity.convertTo(disparity, CV_32F, 1.0 / 16.0);
    return disparity;
}

void saveDisparityPreview(const cv::Mat& disparity, const SgbmParameters& parameters, const std::filesystem::path& pathToFile)
{
    const auto maxDisparityValue{static_cast<double>(parameters.minDisparity + parameters.numDisparities)};

    cv::Mat disparityAs8Bit;
    disparity.convertTo(disparityAs8Bit, CV_8U, 255.0 / maxDisparityValue);

    cv::Mat coloredDisparity;
    cv::applyColorMap(disparityAs8Bit, coloredDisparity, cv::COLORMAP_JET);

    const cv::Mat invalidPixelsMask{disparity < parameters.minDisparity};
    coloredDisparity.setTo(cv::Scalar(0, 0, 0), invalidPixelsMask);

    cv::imwrite(pathToFile.string(), coloredDisparity);
}

}
