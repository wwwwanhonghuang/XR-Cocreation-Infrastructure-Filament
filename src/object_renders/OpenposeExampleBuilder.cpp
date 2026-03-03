// OpenposeExampleBuilder.cpp
#include <object_renders/OpenposeExampleBuilder.hpp>
#include <render/registration.hpp>
#include <utils/asset_loader/vrm_asset_loader.hpp>
#include <memory>

#include <opencv2/opencv.hpp>
#include <memory>
#include <string>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>


bool OpenposeExampleBuilder::configure(const YAML::Node& node) {
    if (!node["name"] || !node["model_path"]) return false;
    mName = node["name"].as<std::string>();
    mModelPath = node["model_path"].as<std::string>();
    return true;
}

bool OpenposeExampleBuilder::build(filament::Engine* engine,
                                filament::Scene* scene,
                                RuntimeContext* runtime) {
    
     // ----------------------------
    // OPENPOSE INITIALIZATION
    // ----------------------------
    printf("Initializing OpenPose...\n");
    
    // Create OpenPose wrapper
    runtime->openpose = std::make_unique<OpenPoseWrapper>();
    
    // Initialize OpenPose with model path (adjust path as needed)
    std::string modelPath = mModelPath; 
    if (!runtime->openpose->initialize(modelPath)) {
        printf("Warning: OpenPose initialization failed. Continuing without pose detection.\n");
    } else {
        // Initialize camera
        runtime->camera.open(0); // 0 = default camera
        if (!runtime->camera.isOpened()) {
            printf("Warning: Could not open camera. Continuing without camera input.\n");
        } else {
            // Set camera properties
            runtime->camera.set(cv::CAP_PROP_FRAME_WIDTH, 640);
            runtime->camera.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
            runtime->camera.set(cv::CAP_PROP_FPS, 30);
            
            printf("Camera initialized successfully: 640x480 @ 30fps\n");
            
            // Create OpenCV window for pose display
            cv::namedWindow("OpenPose - Real-time Pose Detection", cv::WINDOW_NORMAL);
            cv::resizeWindow("OpenPose - Real-time Pose Detection", 640, 480);
            cv::moveWindow("OpenPose - Real-time Pose Detection", 100, 100);
            
            printf("OpenPose window created. Press 'h' to hide, 'q' to quit.\n");
        }
    }
    runtime->mRenderObjects.emplace(mName, this);

    return true;
}
void OpenposeExampleBuilder::postBuild(filament::Engine* engine,
                           filament::Scene* scene,
                           RuntimeContext* runtime)
{

}

void OpenposeExampleBuilder::tick(double dt,
            filament::Engine* engine,
            filament::Scene* scene,
            RuntimeContext* runtime) {
  // 1) Grab frame (read ONCE)
    if (!runtime->camera.read(runtime->currentFrame) ||
        runtime->currentFrame.empty()) {
        fprintf(stderr, "[camera] read failed or empty\n");
        fflush(stderr);
        return;
    }

    // 2) OpenPose
    runtime->lastPoseResult =
        runtime->openpose->processFrame(runtime->currentFrame);

    // 3) Display (NOTE: if imshow doesn't work in this render thread,
    // move this block to a UI thread and only pass frames from here.)
    if (runtime->mShowOpenPoseWindow) {
        const cv::Mat& toShow =
            !runtime->lastPoseResult.renderedFrame.empty()
                ? runtime->lastPoseResult.renderedFrame
                : runtime->currentFrame;

        cv::imshow("OpenPose - Real-time Pose Detection", toShow);
        cv::moveWindow("OpenPose - Real-time Pose Detection",
                       runtime->mOpenPoseWindowX, runtime->mOpenPoseWindowY);

        int key = cv::waitKey(1);
        if (key == 'q' || key == 27) {
            runtime->mRunning = false;
        } else if (key == 'h') {
            runtime->mShowOpenPoseWindow = false;
            cv::destroyWindow("OpenPose - Real-time Pose Detection");
        }
    }
}
REGISTER_RENDER_OBJECT("OpenposeExampleBuilder", OpenposeExampleBuilder);