#pragma once

#pragma push_macro("None")
#undef None

#include <openpose/headers.hpp>
#include <opencv2/opencv.hpp>
#include <memory>
#include <vector>
#include <string>

// Restore None after includes
#pragma pop_macro("None")

struct OpenPoseResult {
    std::vector<float> keypoints;  // All keypoints in format [x1,y1,c1, x2,y2,c2, ...]
    cv::Mat renderedFrame;          // Frame with pose drawn
    int numPeople;                   // Number of detected people
    double processTime;              // Processing time in ms
};

class OpenPoseWrapper {
public:
    OpenPoseWrapper();
    ~OpenPoseWrapper();

    bool initialize(const std::string& modelFolder);
    OpenPoseResult processFrame(const cv::Mat& inputFrame);
    void shutdown();
    bool isInitialized() const { return mInitialized; }

private:
    op::Wrapper mOpenPose{op::ThreadManagerMode::Asynchronous};
    bool mInitialized;
    
    // Configuration parameters
    const op::Point<int> mNetInputSize{368, 368};
    
    // Helper to convert cv::Mat to op::Matrix
    op::Matrix cvMatToOpMatrix(const cv::Mat& cvMat);
    
    // Helper to convert op::Matrix to cv::Mat
    cv::Mat opMatrixToCvMat(const op::Matrix& opMat);
};