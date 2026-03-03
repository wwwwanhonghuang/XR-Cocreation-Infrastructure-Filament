#ifndef APP_HPP
#define APP_HPP

#include <filament/Engine.h>
#include <filament/Renderer.h>
#include <filament/View.h>
#include <filament/Scene.h>
#include <filament/Camera.h>
#include <filament/SwapChain.h>
#include <filament/Material.h>
#include <filament/MaterialInstance.h>
#include <filament/VertexBuffer.h>
#include <filament/IndexBuffer.h>
#include <utils/Entity.h>
#include <opencv2/opencv.hpp>
#include <gltfio/AssetLoader.h>
#include <gltfio/TextureProvider.h>
#include <utils/Path.h>
#include <vector>

// Add these includes at the top of App.hpp if missing
#include <gltfio/ResourceLoader.h>
#include <gltfio/AssetLoader.h>
#include <gltfio/MaterialProvider.h>

#include <utils/NameComponentManager.h> // Fixed: Allocation error
#include <gltfio/ResourceLoader.h>
#include <fstream>
#include <vector>
#include <components/FilaCameraController.hpp>
#include <context/RuntimeContext.hpp>
#include <objects/FilaMesh.hpp>
#include <objects/FilaAsset.hpp>

#include <unordered_map>
#include <yaml-cpp/yaml.h>
#include <render/ObjectRender.hpp>
#include <render/ObjectFactory.hpp>

#include <string>

#include <iostream>
#include <memory>
#include <runtime/ThreadPool.hpp>


namespace filament { class Engine; class Material; class MaterialInstance; }

class App {
public:
    void init(void* nativeWindow, uint32_t width, uint32_t height);
    void render();
    void cleanup();

    std::shared_ptr<RuntimeContext> runtime_context = nullptr;
    void rotateJoint(const char* jointName, float radians);
    bool loadMaterialsFromYaml(const YAML::Node& root);
    bool buildObjectsFromYaml(const YAML::Node& root);
    bool loadPlayPlanFromYaml(const YAML::Node& root);
    void runStage(const std::vector<std::string>& stage, double dt);

    void postInitialization();
private:

    filament::Engine* mEngine = nullptr;
    filament::SwapChain* mSwapChain = nullptr;
    filament::Renderer* mRenderer = nullptr;

    filament::Scene* mScene = nullptr;
    std::unique_ptr<ThreadPool> mPool;


    
    std::unordered_map<std::string, std::unique_ptr<ObjectRender>> mRenderObjects;


    std::shared_ptr<FilaAsset> mAvatarAsset = nullptr;




    utils::Entity mLightEntity;



    cv::VideoCapture mCap;
    cv::Mat mFrame;
    bool mCameraOpen = false;


    std::unique_ptr<FilaMesh> mFloor; 


    bool mRunning = true;

};

#endif