#ifndef RUNTIME_CONTEXT_HPP
#define RUNTIME_CONTEXT_HPP
#include <context/BaseContext.hpp>
#include <components/FilaCameraController.hpp>
#include <utils/NameComponentManager.h>
#include <opencv2/opencv.hpp>
#include <memory>
#include <gltfio/MaterialProvider.h>
#include <gltfio/AssetLoader.h>
#include <gltfio/ResourceLoader.h>
#include <gltfio/materials/uberarchive.h>
#include <objects/FilaMesh.hpp>
#include <render/ObjectRender.hpp>
#include <motion_capture/OpenPoseWrapper.hpp>
class OpenPoseWrapper;

struct BoneRest {
    filament::math::float3 t;
    filament::math::quatf  r;
    bool valid = false;
};
struct MaterialDeleter {
    filament::Engine* engine = nullptr;
    void operator()(filament::Material* m) const noexcept;
};

using MaterialPtr = std::unique_ptr<filament::Material, MaterialDeleter>;




class RuntimeContext : public BaseContext{
public:
    bool mRunning = true;
    bool mLeftClick = false;
    bool mRightClick = false;
    
    // Filament core objects for this specific session
    filament::Engine* engine = nullptr;
    filament::View* view = nullptr;
    std::shared_ptr<FilaCameraController> cameraController = nullptr;

    utils::NameComponentManager* mNameManager = nullptr;
    filament::gltfio::AssetLoader* mAssetLoader = nullptr;
    std::unordered_map<std::string, utils::Entity> fbxNodes;


    std::unique_ptr<OpenPoseWrapper> openpose;
    cv::VideoCapture camera;
    cv::Mat currentFrame;
    OpenPoseResult lastPoseResult;
    bool useCamera = true;
    int cameraId = 0;  // Default camera
    std::unordered_map<std::string, BoneRest> boneRest;

    // Optional: Store pose data for avatar control
    struct {
        // Neck
        float neckX = 0, neckY = 0, neckConf = 0;
        // Right arm
        float rShoulderX = 0, rShoulderY = 0, rShoulderConf = 0;
        float rElbowX = 0, rElbowY = 0, rElbowConf = 0;
        float rWristX = 0, rWristY = 0, rWristConf = 0;
        // Left arm
        float lShoulderX = 0, lShoulderY = 0, lShoulderConf = 0;
        float lElbowX = 0, lElbowY = 0, lElbowConf = 0;
        float lWristX = 0, lWristY = 0, lWristConf = 0;
    } pose2D;


    bool mShowOpenPoseWindow = true;
    int mOpenPoseWindowX = 100;
    int mOpenPoseWindowY = 100;
    int mOpenPoseWindowWidth = 640;
    int mOpenPoseWindowHeight = 480;

    std::unordered_map<std::string, MaterialPtr> mMaterials; // key: material id
    std::unordered_map<std::string, std::shared_ptr<FilaObject>> mObjects; // key: object name
    std::unordered_map<std::string, std::shared_ptr<ObjectRender>> mRenderObjects; // key: object name

    std::vector<std::vector<std::string>> mPlayPlan; // rows = stages

    filament::View* mView = nullptr;



};

#endif

