#include "evaluation.hpp"

#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string>

namespace sgbm
{

cv::Mat readPfmFile(const std::filesystem::path& pathToFile)
{
    if (!std::filesystem::exists(pathToFile))
    {
        throw std::invalid_argument("Fatal Error. PFM file does not exist: " + pathToFile.string());
    }

    auto file{std::ifstream{pathToFile, std::ios::binary}};
    std::string fileType;
    int imageWidth{0};
    int imageHeight{0};
    double scale{0.0};
    file >> fileType >> imageWidth >> imageHeight >> scale;

    if (fileType != "Pf")
    {
        throw std::runtime_error("Fatal Error. Only single channel PFM files (Pf) are supported");
    }
    if (scale >= 0.0)
    {
        throw std::runtime_error("Fatal Error. Only little-endian PFM files are supported");
    }
    file.get();

    cv::Mat disparity(imageHeight, imageWidth, CV_32F);
    const auto rowSizeInBytes{static_cast<std::streamsize>(imageWidth * sizeof(float))};
    for (int rowIndex{imageHeight - 1}; rowIndex >= 0; --rowIndex)
    {
        file.read(reinterpret_cast<char*>(disparity.ptr<float>(rowIndex)), rowSizeInBytes);
    }

    if (!file)
    {
        throw std::runtime_error("Fatal Error. PFM file is incomplete: " + pathToFile.string());
    }

    return disparity;
}

EvaluationResult evaluateDisparity(const cv::Mat& computedDisparity, const cv::Mat& referenceDisparity, const int minDisparity, const double badPixelThreshold)
{
    if (computedDisparity.size() != referenceDisparity.size())
    {
        throw std::runtime_error("Fatal Error. Reference disparity has different size than input images");
    }

    auto referencePixelCount{0};
    auto comparedPixelCount{0};
    auto badPixelCount{0};
    auto sumOfAbsoluteErrors{0.0};
    auto sumOfSquaredErrors{0.0};

    for (int rowIndex{0}; rowIndex < referenceDisparity.rows; ++rowIndex)
    {
        for (int columnIndex{0}; columnIndex < referenceDisparity.cols; ++columnIndex)
        {
            const auto referenceValue{referenceDisparity.at<float>(rowIndex, columnIndex)};
            const auto computedValue{computedDisparity.at<float>(rowIndex, columnIndex)};

            if (!std::isfinite(referenceValue))
            {
                continue;
            }
            ++referencePixelCount;

            if (computedValue < static_cast<float>(minDisparity))
            {
                continue;
            }

            const auto absoluteError{std::fabs(static_cast<double>(computedValue) - static_cast<double>(referenceValue))};
            sumOfAbsoluteErrors += absoluteError;
            sumOfSquaredErrors += absoluteError * absoluteError;
            ++comparedPixelCount;
            if (absoluteError > badPixelThreshold)
            {
                ++badPixelCount;
            }
        }
    }

    EvaluationResult result;
    result.comparedPixelCount = comparedPixelCount;
    if (comparedPixelCount > 0)
    {
        result.meanAbsoluteError = sumOfAbsoluteErrors / comparedPixelCount;
        result.rootMeanSquareError = std::sqrt(sumOfSquaredErrors / comparedPixelCount);
        result.badPixelPercentage = 100.0 * badPixelCount / comparedPixelCount;
    }
    if (referencePixelCount > 0)
    {
        result.coveragePercentage = 100.0 * comparedPixelCount / referencePixelCount;
    }

    return result;
}

void saveEvaluationReport(const EvaluationResult& result, const double badPixelThreshold, const std::filesystem::path& pathToFile)
{
    auto file{std::ofstream{pathToFile}};
    if (!file.is_open())
    {
        throw std::runtime_error("Fatal Error. Cannot write file: " + pathToFile.string());
    }

    file << "compared pixels: " << result.comparedPixelCount << "\n";
    file << "coverage [%]: " << result.coveragePercentage << "\n";
    file << "MAE [px]: " << result.meanAbsoluteError << "\n";
    file << "RMSE [px]: " << result.rootMeanSquareError << "\n";
    file << "bad pixels (error > " << badPixelThreshold << " px) [%]: " << result.badPixelPercentage << "\n";
}

}
