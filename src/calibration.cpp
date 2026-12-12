#include "calibration.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace sgbm
{

std::vector<double> parseMatrix(std::string matrixText);

CameraCalibration readCalibrationFile(const std::filesystem::path& pathToFile)
{
    if (!std::filesystem::exists(pathToFile))
    {
        throw std::invalid_argument("Fatal Error. Calibration file does not exist: " + pathToFile.string());
    }

    auto file{std::ifstream{pathToFile}};
    CameraCalibration calibration;

    for (std::string line; std::getline(file, line, '\n');)
    {
        const auto equalSignPosition{line.find('=')};
        if (equalSignPosition == std::string::npos)
        {
            continue;
        }

        const auto key{line.substr(0, equalSignPosition)};
        const auto value{line.substr(equalSignPosition + 1)};

        if (key == "cam0")
        {
            const auto cameraMatrix{parseMatrix(value)};
            if (cameraMatrix.size() != 9)
            {
                throw std::runtime_error("Fatal Error. Camera matrix in calibration file is malformed");
            }
            calibration.focalLength = cameraMatrix[0];
            calibration.principalPointX = cameraMatrix[2];
            calibration.principalPointY = cameraMatrix[5];
        }
        else if (key == "doffs")
        {
            calibration.disparityOffset = std::stod(value);
        }
        else if (key == "baseline")
        {
            calibration.baseline = std::stod(value);
        }
        else if (key == "ndisp")
        {
            calibration.maxDisparity = std::stoi(value);
        }
    }

    if (calibration.focalLength <= 0.0 || calibration.baseline <= 0.0)
    {
        throw std::runtime_error("Fatal Error. Calibration file does not contain cam0 or baseline");
    }

    return calibration;
}

std::vector<double> parseMatrix(std::string matrixText)
{
    std::replace(matrixText.begin(), matrixText.end(), '[', ' ');
    std::replace(matrixText.begin(), matrixText.end(), ']', ' ');
    std::replace(matrixText.begin(), matrixText.end(), ';', ' ');

    std::istringstream matrixStream{matrixText};
    std::vector<double> matrixValues;
    for (double value; matrixStream >> value;)
    {
        matrixValues.push_back(value);
    }
    return matrixValues;
}

}
