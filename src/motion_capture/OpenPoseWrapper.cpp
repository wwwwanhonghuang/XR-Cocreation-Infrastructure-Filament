#include <motion_capture/OpenPoseWrapper.hpp>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <openpose/utilities/openCv.hpp>
// For displaying text on image
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

OpenPoseWrapper::OpenPoseWrapper() : mInitialized(false) {}

OpenPoseWrapper::~OpenPoseWrapper() {
    shutdown();
}
op::Matrix OpenPoseWrapper::cvMatToOpMatrix(const cv::Mat& cvMat) {
    // Convert cv::Mat to op::Matrix
    cv::Mat rgbMat;
    if (cvMat.channels() == 3) {
        cv::cvtColor(cvMat, rgbMat, cv::COLOR_BGR2RGB);
    } else {
        rgbMat = cvMat.clone();
    }
    
    // Create op::Matrix with the same dimensions and type
    op::Matrix opMatrix(rgbMat.rows, rgbMat.cols, rgbMat.type());
    
    // Get pointer to opMatrix data
    unsigned char* opData = opMatrix.data();
    
    // Copy data
    if (rgbMat.isContinuous()) {
        std::memcpy(opData, rgbMat.data, rgbMat.total() * rgbMat.elemSize());
    } else {
        for (int row = 0; row < rgbMat.rows; ++row) {
            std::memcpy(
                opData + row * rgbMat.cols * rgbMat.elemSize(),
                rgbMat.ptr(row),
                rgbMat.cols * rgbMat.elemSize()
            );
        }
    }
    
    return opMatrix;
}
cv::Mat OpenPoseWrapper::opMatrixToCvMat(const op::Matrix& opMat) {
    cv::Mat cvMat(opMat.rows(), opMat.cols(), CV_8UC3);
    
    op::Matrix& nonConstOpMat = const_cast<op::Matrix&>(opMat);
    unsigned char* opData = nonConstOpMat.data();
    
    // Copy data from op::Matrix to cv::Mat
    if (opMat.isContinuous() && cvMat.isContinuous()) {
        std::memcpy(cvMat.data, opData, cvMat.total() * cvMat.elemSize());
    } else {
        for (int row = 0; row < opMat.rows(); ++row) {
            std::memcpy(
                cvMat.ptr(row),
                opData + row * opMat.cols() * 3,
                opMat.cols() * 3
            );
        }
    }
    
    return cvMat;
}

bool OpenPoseWrapper::initialize(const std::string& modelFolder) {
    try {
        printf("Initializing OpenPose with model folder: %s\n", modelFolder.c_str());

        // Configure OpenPose - use only what's available in 1.7.0
        op::WrapperStructPose poseParams;
        poseParams.modelFolder = op::String(modelFolder.c_str());
        poseParams.renderMode = op::RenderMode::None;
        poseParams.renderThreshold = 0.05f;
        poseParams.enableGoogleLogging = false;
        poseParams.numberPeopleMax = 1;
        poseParams.poseModel = op::PoseModel::BODY_25;
        poseParams.netInputSize = op::Point<int>{192, 192};
        poseParams.poseMode = op::PoseMode::Enabled;
        poseParams.gpuNumber = 1;
        poseParams.gpuNumberStart = 0;

        op::WrapperStructGui guiParams;
        guiParams.displayMode = op::DisplayMode::NoDisplay;
        op::WrapperStructInput inputParams;
        op::WrapperStructOutput outputParams;
        outputParams.verbose = false;
        
        // Configure the wrapper
        mOpenPose.configure(poseParams);
        mOpenPose.configure(inputParams);
        mOpenPose.configure(outputParams);
        mOpenPose.configure(guiParams);
        printf("Starting OpenPose...\n");
        mOpenPose.start();
        printf("Model folder: %s\n", modelFolder.c_str());
        mInitialized = true;
        printf("OpenPose initialized successfully\n");
        return true;
    }
    catch (const std::exception& e) {
        printf("OpenPose initialization failed: %s\n", e.what());
        return false;
    }
}

// Helper function to draw keypoints on the frame
void drawKeypoints(cv::Mat& frame, const std::vector<float>& keypoints, int numPeople, int numKeypoints = 25) {
    if (keypoints.empty() || numPeople == 0) return;
    
    // Colors for different body parts (BGR format)
    const cv::Scalar colors[] = {
        cv::Scalar(0, 255, 255),   // Yellow - Nose/Head
        cv::Scalar(255, 0, 255),   // Magenta - Neck
        cv::Scalar(255, 0, 0),     // Blue - Right arm
        cv::Scalar(0, 255, 0),     // Green - Left arm
        cv::Scalar(0, 0, 255),     // Red - Torso
        cv::Scalar(255, 255, 0),   // Cyan - Right leg
        cv::Scalar(255, 128, 0)    // Orange - Left leg
    };
    
    // Define connections between keypoints for skeleton drawing
    const std::vector<std::pair<int, int>> skeleton = {
        {1, 2}, {1, 5}, {2, 3}, {3, 4}, {5, 6}, {6, 7},  // Arms
        {1, 8}, {8, 9}, {9, 10}, {10, 11}, {8, 12}, {12, 13}, {13, 14},  // Torso and legs
        {1, 0}, {0, 15}, {15, 17}, {0, 16}, {16, 18},  // Head and face
        {11, 22}, {22, 23}, {23, 24}, {14, 19}, {19, 20}, {20, 21}  // Feet
    };
    
    // Process each detected person
    for (int person = 0; person < numPeople; person++) {
        int personOffset = person * numKeypoints * 3;
        
        // Draw connections (skeleton)
        for (const auto& connection : skeleton) {
            int part1 = connection.first;
            int part2 = connection.second;
            
            int idx1 = personOffset + part1 * 3;
            int idx2 = personOffset + part2 * 3;
            
            if (idx1 + 2 < (int)keypoints.size() && idx2 + 2 < (int)keypoints.size()) {
                float conf1 = keypoints[idx1 + 2];
                float conf2 = keypoints[idx2 + 2];
                
                // Only draw if confidence is high enough
                if (conf1 > 0.3 && conf2 > 0.3) {
                    cv::Point pt1(keypoints[idx1], keypoints[idx1 + 1]);
                    cv::Point pt2(keypoints[idx2], keypoints[idx2 + 1]);
                    
                    // Different color for different body regions
                    cv::Scalar color;
                    if (part1 <= 1 || part2 <= 1) color = colors[0];  // Head/Neck
                    else if (part1 >= 2 && part1 <= 4) color = colors[1];  // Right arm
                    else if (part1 >= 5 && part1 <= 7) color = colors[2];  // Left arm
                    else if (part1 >= 8 && part1 <= 14) color = colors[3];  // Torso/Legs
                    else color = colors[4];  // Feet
                    
                    cv::line(frame, pt1, pt2, color, 2);
                }
            }
        }
        
        // Draw keypoints
        for (int part = 0; part < numKeypoints; part++) {
            int idx = personOffset + part * 3;
            
            if (idx + 2 < (int)keypoints.size()) {
                float x = keypoints[idx];
                float y = keypoints[idx + 1];
                float conf = keypoints[idx + 2];
                
                if (conf > 0.3) {  // Only show confident detections
                    cv::Point center(x, y);
                    
                    // Different colors for different parts
                    cv::Scalar color;
                    if (part == 0) color = colors[0];  // Nose
                    else if (part == 1) color = colors[0];  // Neck
                    else if (part >= 2 && part <= 4) color = colors[1];  // Right arm
                    else if (part >= 5 && part <= 7) color = colors[2];  // Left arm
                    else if (part >= 8 && part <= 14) color = colors[3];  // Torso/Legs
                    else color = colors[4];  // Feet
                    
                    // Draw circle for keypoint
                    cv::circle(frame, center, 5, color, -1);
                    
                    // Add part number for debugging (optional)
                    // cv::putText(frame, std::to_string(part), center, 
                    //            cv::FONT_HERSHEY_SIMPLEX, 0.5, color, 1);
                }
            }
        }
    }
}

// Helper function to print coordinates to console
void printCoordinates(const std::vector<float>& keypoints, int numPeople, double processTime) {
    if (keypoints.empty() || numPeople == 0) return;
    
    printf("\033[2J\033[H");  // Clear screen and move cursor to home
    printf("========================================\n");
    printf("   REAL-TIME POSE DETECTION\n");
    printf("========================================\n");
    printf("People detected: %d\n", numPeople);
    printf("Processing time: %.2f ms (%.1f FPS)\n", processTime, 1000.0/processTime);
    printf("========================================\n");
    
    const char* partNames[] = {
        "Nose", "Neck", "RShoulder", "RElbow", "RWrist",
        "LShoulder", "LElbow", "LWrist", "MidHip", "RHip",
        "RKnee", "RAnkle", "LHip", "LKnee", "LAnkle",
        "REye", "LEye", "REar", "LEar", "LBigToe",
        "LSmallToe", "LHeel", "RBigToe", "RSmallToe", "RHeel"
    };
    
    // Print for first person
    if (numPeople >= 1) {
        printf("\nPerson 1 Keypoints (confident detections > 0.3):\n");
        printf("%-12s %-8s %-8s %-8s\n", "Part", "X", "Y", "Conf");
        printf("----------------------------------------\n");
        
        for (int part = 0; part < 25; part++) {
            int idx = part * 3;
            float x = keypoints[idx];
            float y = keypoints[idx + 1];
            float conf = keypoints[idx + 2];
            
            if (conf > 0.3) {
                printf("%-12s %-8.1f %-8.1f %-8.2f\n", 
                       partNames[part], x, y, conf);
            }
        }
    }
    
    printf("========================================\n");
}
OpenPoseResult OpenPoseWrapper::processFrame(const cv::Mat& inputFrame) {
    OpenPoseResult result;
    result.numPeople = 0;
    result.processTime = 0.0;
    result.renderedFrame = inputFrame.clone(); // ALWAYS have something to show

    if (!mInitialized || inputFrame.empty()) {
        return result;
    }

    try {
        auto startTime = std::chrono::high_resolution_clock::now();

        auto datum = std::make_shared<op::Datum>();

        // IMPORTANT: Use OpenPose helper (BGR cv::Mat is OK; OpenPose handles it)
        datum->cvInputData = OP_CV2OPCONSTMAT(inputFrame); // or OP_CV2OPMAT

        auto datumsPtr = std::make_shared<std::vector<std::shared_ptr<op::Datum>>>();
        datumsPtr->emplace_back(datum);
        
        const bool ok = mOpenPose.emplaceAndPop(datumsPtr);
        if (!ok || datumsPtr->empty() || !datumsPtr->at(0)) {
            auto endTime = std::chrono::high_resolution_clock::now();
            result.processTime = std::chrono::duration<double, std::milli>(endTime - startTime).count();
            return result;
        }

        auto& outputDatum = datumsPtr->at(0);

        // Pose keypoints
        if (!outputDatum->poseKeypoints.empty()) {
            const auto& keypoints = outputDatum->poseKeypoints;
            result.numPeople = keypoints.getSize(0);

            result.keypoints.resize((size_t)keypoints.getVolume());
            for (int i = 0; i < keypoints.getVolume(); ++i) {
                result.keypoints[i] = keypoints[i];
            }

            // Draw keypoints on our own frame (since renderMode=None)
            drawKeypoints(result.renderedFrame, result.keypoints, result.numPeople);
        }

        auto endTime = std::chrono::high_resolution_clock::now();
        result.processTime = std::chrono::duration<double, std::milli>(endTime - startTime).count();

#ifdef OP_DEBUG
        fprintf(stderr, "[openpose] ok=%d people=%d kps=%zu time=%.2fms\n",
                (int)ok, result.numPeople, result.keypoints.size(), result.processTime);
        fflush(stderr);
#endif
    } catch (const std::exception& e) {
        fprintf(stderr, "OpenPose processing error: %s\n", e.what());
        fflush(stderr);
    }

    return result;
}

void OpenPoseWrapper::shutdown() {
    if (mInitialized) {
        mOpenPose.stop();
        mInitialized = false;
        printf("OpenPose shut down\n");
    }
}