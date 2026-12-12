#pragma once

#include <opencv2/core.hpp>

#include <filesystem>

namespace sgbm
{

struct EvaluationResult
{
    double meanAbsoluteError{0.0};
    double rootMeanSquareError{0.0};
    double badPixelPercentage{0.0};
    double coveragePercentage{0.0};
    int comparedPixelCount{0};
};

cv::Mat readPfmFile(const std::filesystem::path& pathToFile);
EvaluationResult evaluateDisparity(const cv::Mat& computedDisparity, const cv::Mat& referenceDisparity, const int minDisparity, const double badPixelThreshold);
void saveEvaluationReport(const EvaluationResult& result, const double badPixelThreshold, const std::filesystem::path& pathToFile);

}
