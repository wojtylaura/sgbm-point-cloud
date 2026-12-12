#include "calibration.hpp"
#include "disparity.hpp"
#include "evaluation.hpp"
#include "point_cloud.hpp"

#include <opencv2/imgcodecs.hpp>

#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

struct ProgramOptions
{
    std::filesystem::path inputFolder{};
    std::filesystem::path outputFolder{"output"};
    int numDisparities{0};
    int blockSize{5};
    double badPixelThreshold{2.0};
};

void printUsage(const std::string& programName);
bool parseArguments(const int argc, char* argv[], ProgramOptions& options);
int roundUpToMultipleOf16(const int value);

int main(int argc, char* argv[])
{
    ProgramOptions options;
    if (!parseArguments(argc, argv, options))
    {
        printUsage(argv[0]);
        return EXIT_FAILURE;
    }

    try
    {
        if (!std::filesystem::exists(options.inputFolder))
        {
            throw std::invalid_argument("Fatal Error. Input folder does not exist: " + options.inputFolder.string());
        }

        const auto leftImagePath{options.inputFolder / "im0.png"};
        const auto rightImagePath{options.inputFolder / "im1.png"};
        const auto calibrationPath{options.inputFolder / "calib.txt"};
        const auto referenceDisparityPath{options.inputFolder / "disp0.pfm"};

        const auto leftImage{cv::imread(leftImagePath.string(), cv::IMREAD_COLOR)};
        const auto rightImage{cv::imread(rightImagePath.string(), cv::IMREAD_COLOR)};
        if (leftImage.empty() || rightImage.empty())
        {
            std::cerr << "Fatal Error. Cannot read im0.png or im1.png from " << options.inputFolder << "\n";
            return EXIT_FAILURE;
        }
        if (leftImage.size() != rightImage.size())
        {
            std::cerr << "Fatal Error. Left and right images have different sizes\n";
            return EXIT_FAILURE;
        }

        const auto calibration{sgbm::readCalibrationFile(calibrationPath)};

        auto requestedDisparities{options.numDisparities};
        if (requestedDisparities <= 0)
        {
            requestedDisparities = calibration.maxDisparity > 0 ? calibration.maxDisparity : 64;
        }

        sgbm::SgbmParameters sgbmParameters;
        sgbmParameters.numDisparities = roundUpToMultipleOf16(requestedDisparities);
        sgbmParameters.blockSize = options.blockSize;

        std::cout << "images: " << leftImage.cols << " x " << leftImage.rows << " px\n";
        std::cout << "sgbm: numDisparities = " << sgbmParameters.numDisparities << ", blockSize = " << sgbmParameters.blockSize << "\n";

        std::filesystem::create_directories(options.outputFolder);

        const auto disparity{sgbm::computeDisparity(leftImage, rightImage, sgbmParameters)};
        const auto disparityPreviewPath{options.outputFolder / "disparity.png"};
        sgbm::saveDisparityPreview(disparity, sgbmParameters, disparityPreviewPath);
        std::cout << "saved disparity map: " << disparityPreviewPath.string() << "\n";

        const auto pointCloud{sgbm::createPointCloud(disparity, leftImage, calibration, sgbmParameters.minDisparity)};
        const auto pointCloudPath{options.outputFolder / "point_cloud.ply"};
        sgbm::savePointCloudToPly(pointCloud, pointCloudPath);
        std::cout << "saved point cloud (" << pointCloud.size() << " points): " << pointCloudPath.string() << "\n";

        if (!std::filesystem::exists(referenceDisparityPath))
        {
            std::cout << "no disp0.pfm found, evaluation skipped\n";
            return EXIT_SUCCESS;
        }

        const auto referenceDisparity{sgbm::readPfmFile(referenceDisparityPath)};
        const auto evaluation{sgbm::evaluateDisparity(disparity, referenceDisparity, sgbmParameters.minDisparity, options.badPixelThreshold)};
        const auto reportPath{options.outputFolder / "evaluation.txt"};
        sgbm::saveEvaluationReport(evaluation, options.badPixelThreshold, reportPath);

        std::cout << "evaluation against disp0.pfm:\n";
        std::cout << "  coverage: " << evaluation.coveragePercentage << " %\n";
        std::cout << "  MAE: " << evaluation.meanAbsoluteError << " px\n";
        std::cout << "  RMSE: " << evaluation.rootMeanSquareError << " px\n";
        std::cout << "  bad pixels (> " << options.badPixelThreshold << " px): " << evaluation.badPixelPercentage << " %\n";
        std::cout << "saved report: " << reportPath.string() << "\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "program ended with exception: " << e.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

void printUsage(const std::string& programName)
{
    std::cerr << "Usage: " << programName << " <input_folder> [options]\n\n"
              << "input_folder must contain: im0.png (left), im1.png (right), calib.txt\n"
              << "optional: disp0.pfm (reference disparity used for evaluation)\n\n"
              << "options:\n"
              << "  --output <folder>          output folder (default: output)\n"
              << "  --num-disparities <value>  disparity range, multiple of 16 (default: ndisp from calib.txt)\n"
              << "  --block-size <value>       SGBM block size, odd number (default: 5)\n"
              << "  --bad-threshold <value>    error threshold in pixels for evaluation (default: 2.0)\n"
              << "  --help                     show this message\n";
}

bool parseArguments(const int argc, char* argv[], ProgramOptions& options)
{
    for (int argumentIndex{1}; argumentIndex < argc; ++argumentIndex)
    {
        const std::string argument{argv[argumentIndex]};
        const auto hasNextValue{argumentIndex + 1 < argc};

        if (argument == "--help" || argument == "-h")
        {
            return false;
        }
        else if (argument == "--output" && hasNextValue)
        {
            options.outputFolder = argv[++argumentIndex];
        }
        else if (argument == "--num-disparities" && hasNextValue)
        {
            options.numDisparities = std::stoi(argv[++argumentIndex]);
        }
        else if (argument == "--block-size" && hasNextValue)
        {
            options.blockSize = std::stoi(argv[++argumentIndex]);
        }
        else if (argument == "--bad-threshold" && hasNextValue)
        {
            options.badPixelThreshold = std::stod(argv[++argumentIndex]);
        }
        else if (argument.rfind("--", 0) == 0)
        {
            std::cerr << "unknown option or missing value: " << argument << "\n";
            return false;
        }
        else
        {
            options.inputFolder = argument;
        }
    }

    return !options.inputFolder.empty();
}

int roundUpToMultipleOf16(const int value)
{
    return ((value + 15) / 16) * 16;
}
