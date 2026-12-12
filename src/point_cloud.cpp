#include "point_cloud.hpp"

#include <fstream>
#include <stdexcept>

namespace sgbm
{

PointCloud createPointCloud(const cv::Mat& disparity, const cv::Mat& leftImage, const CameraCalibration& calibration, const int minDisparity)
{
    PointCloud pointCloud;
    pointCloud.reserve(static_cast<std::size_t>(disparity.rows) * static_cast<std::size_t>(disparity.cols));

    for (int rowIndex{0}; rowIndex < disparity.rows; ++rowIndex)
    {
        for (int columnIndex{0}; columnIndex < disparity.cols; ++columnIndex)
        {
            const auto pixelDisparity{disparity.at<float>(rowIndex, columnIndex)};
            if (pixelDisparity < static_cast<float>(minDisparity) || pixelDisparity <= 0.0f)
            {
                continue;
            }

            const auto depth{calibration.baseline * calibration.focalLength / (pixelDisparity + calibration.disparityOffset)};
            const auto coordinateX{(columnIndex - calibration.principalPointX) * depth / calibration.focalLength};
            const auto coordinateY{(rowIndex - calibration.principalPointY) * depth / calibration.focalLength};

            const auto position{cv::Point3f{static_cast<float>(coordinateX), static_cast<float>(coordinateY), static_cast<float>(depth)}};
            const auto color{leftImage.at<cv::Vec3b>(rowIndex, columnIndex)};
            pointCloud.push_back(ColoredPoint{position, color});
        }
    }

    pointCloud.shrink_to_fit();
    return pointCloud;
}

void savePointCloudToPly(const PointCloud& pointCloud, const std::filesystem::path& pathToFile)
{
    auto file{std::ofstream{pathToFile}};
    if (!file.is_open())
    {
        throw std::runtime_error("Fatal Error. Cannot write file: " + pathToFile.string());
    }

    file << "ply\n";
    file << "format ascii 1.0\n";
    file << "element vertex " << pointCloud.size() << "\n";
    file << "property float x\n";
    file << "property float y\n";
    file << "property float z\n";
    file << "property uchar red\n";
    file << "property uchar green\n";
    file << "property uchar blue\n";
    file << "end_header\n";

    for (const auto& point: pointCloud)
    {
        const auto& [position, color]{point};
        file << position.x << " " << position.y << " " << position.z << " "
             << static_cast<int>(color[2]) << " " << static_cast<int>(color[1]) << " " << static_cast<int>(color[0]) << "\n";
    }
}

}
